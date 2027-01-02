// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Club Rap & Footwork": pack 4 of docs/presets-500-plan.md, for the fast, bouncing
// club-rap scenes: Jersey, Baltimore and Philly club, footwork and juke, ghettotech, Miami bass,
// New Orleans bounce, crunk and hyphy. The bank had no single-pitch kick-bass, no squeak, no
// shouted hit and no long Miami-style boom; this pack brings them, with the drums, chops and
// calls that sit around them. Every sound is held to the plan's solid, polished and novelty
// checks; no name carries a genre word, and the scenes live in the notes and tags.
//
// The owner's priority for the pack (2027-01-02): not small, weak or brittle, and not washed out.
// So every kick and bass has a real sub and a firm front, drive for density and a triangle or
// drive above 100 Hz; the drums are layered and clipped to hit full; the chord has a root an
// octave down; nothing rings on through an effect. M3 and M4 are dry or short at zero.
//
// It also plays the pack's own new material (docs/design-new-material.md): the Rubber table
// (Spring Squeak's chirp, Comb Squeal's lead) and the Rubber Squeak sample (Spring Squeak).
//
// The brief, one line per sound (role, then behaviour):
//   Bass      One Pitch Boom (a kick-bass for one key: the Kick sample over a sine that drops in
//             and rings 0.6 s), Trunk Rattler (a long sub that sinks 2 semitones over 1.5 s while
//             held, with a folded rattle on top), Hop Sub (a short sub that flicks up toward an
//             octave, the harder the hit the higher), Wobbly Slap (a square through a formant
//             filter wobbling in sixteenths, over a clean sine), Stutter Sub (a sub retriggered
//             in sixteenth triplets, each hit left to chance by S1)
//   Drums     Spring Squeak (the Rubber table chirping up and down under FM through BP 24, over
//             the Rubber Squeak sample), Choppy Kick (the two kick samples cut to 120 ms, pushed
//             by Transient, over a fixed sine), Snap Stack (the Clap sample, a noise burst and a
//             3 ms doubling), Skitter Tom (the high tom, very short, its pitch random by up to 2
//             semitones a hit), Crack Clap (the Clap sample through a Peak boost at 2 kHz, with
//             the Snare Crack's edge), Fast Hat (the open hat choked at 80 ms, 3 semitones up),
//             Hollow Rim (the Rim sample through a comb tuned to the key)
//   Sequence  Skeleton Kick (a kick-bass on the 1st, 5th, 9th, 12th and 15th sixteenths),
//             Triplet Hats (noise hats in eighth triplets, S2 accenting them), Chop Rhythm (a
//             formant tone gated in sixteenths and repeated by Stutter), Clap Roll (claps in
//             sixteenths that roll into thirty-seconds as the wheel rises)
//   FX        Scratch Cut (a saw and noise scratched back and forth and cut), Trill Call (a
//             two-tone whistle trill at 30 Hz), Rewind Spin (pitch racing up, then down past
//             where it started, on tape)
//   Lead      Comb Squeal (the Rubber table through a screaming comb, scooping up into each
//             note), Bleat Lead (a nasal formant lead with a 9 Hz tremolo), Chirp Lead (each note
//             chirps up from an octave below in 25 ms)
//   Vocal     Hey Hit (a shout of noise and a glottal tone through an "eh" formant, its pitch
//             falling fast), Chant Stack (the Choir Aah sample stacked a fifth up and thickened)
//   Chords    Menace Stab (a dark stab of saws and a square over a sine on the root, falling
//             three semitones as it is let go) - a kind of sound the owner dropped before, built
//             to be judged
//
// Tempo-locked patterns carry no tune: hits, rests, accents and chance over the held note.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // One hit that falls away fast: 1 down to 0 across one LFO cycle, steeper as `curve` rises.
    LfoShape hit (float curve)
    {
        LfoShape s;
        s.add (0.0f, 1.0f, -curve);
        s.add (1.0f, 0.0f);
        return s;
    }

    // A clap's three quick slaps, about 5 ms apart at a thirty-second, then the tail.
    LfoShape slaps()
    {
        LfoShape s;
        s.add (0.00f, 1.0f, -0.6f);
        s.add (0.07f, 0.15f);
        s.add (0.08f, 0.9f, -0.6f);
        s.add (0.15f, 0.15f);
        s.add (0.16f, 0.85f, -0.7f);
        s.add (1.00f, 0.0f);
        return s;
    }

    // A record pulled back: up fast from the middle, then down past it and slowing, once.
    LfoShape spinBack()
    {
        LfoShape s;
        s.add (0.00f, 0.5f, 0.3f);
        s.add (0.30f, 1.0f, -0.2f);
        s.add (1.00f, 0.08f);
        return s;
    }
}

void addClubRap (Bank& b)
{
    b.pack ("Club Rap & Footwork");

    // =========================================================================================
    // Bass
    // =========================================================================================
    b.add ("Bass", "One Pitch Boom", "A kick bass for Jersey club, Baltimore club and club rap, made to be played on one key: the Kick sample's hit over a sine that drops into its note in a blink and booms for about six tenths of a second, thickened by a tube and a triangle an octave up. Play the bouncing kick pattern on the song's root, and move it only where the chords demand; a new hit cuts the last. M1 tone, M2 punch, M3 length, M4 sub; hard hits knock harder, and the mod wheel lengthens the boom.")
        .sample (A, "Kick", 0.7f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.9f).phase (B, 0.0f, 0.0f)
        .wave (C, "Triangle", 0.0f, 0.24f).tune (C, 1).phase (C, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.0f, true)
        .env (1, 0.0f, 0.045f, 0.0f, 0.03f).mod (M::Env2, pitch (B), st (7.0f)).mod (M::Env2, pitch (C), st (7.0f))
        .filter (0, FT::LP24, 3200.0f, 0.1f)
        .env (0, 0.0005f, 0.6f, 0.0f, 0.12f).envShape (0, 0.0f, -0.2f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.35f, 0.6f)
        .transient (0.35f, -0.1f, 0.5f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .mod (M::Velocity, level (A), 0.3f).mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "PUNCH").mod (M::Macro2, pid::TransAttack, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.35f)
        .tags ({ "house", "hip-hop", "electro", "punchy", "sub", "deep", "short", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Trunk Rattler", "A long sub boom for Miami bass and crunk with a slow pitch drop: it sinks two semitones over a second and a half while the key is held, with a folded rattle riding on top and a triangle an octave up, so it fills the car and still reads on a phone. Hold it under fast drums for as long as the boom should last; it stops clean the moment you let go. M1 tone, M2 rattle, M3 sink time, M4 sub; hard notes rattle harder, and the mod wheel opens the top.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.0f, true)
        .env (1, 1.5f, 0.0f, 1.0f, 2.0f).envShape (1, 0.25f, 0.0f, 0.0f).mod (M::Env2, pitch (A), -st (2.0f)).mod (M::Env2, pitch (B), -st (2.0f))
        .env (2, 0.0f, 0.025f, 0.0f, 0.02f).mod (M::Env3, pitch (A), st (4.0f)).mod (M::Env3, pitch (B), st (4.0f))
        .env (0, 0.001f, 3.0f, 0.8f, 0.12f)
        .mono (0.0f, false)
        .dist (DistType::SineFold, 0.35f, 0.35f)
        .fxFilter (FT::LP24, 2600.0f, 0.1f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .mod (M::ModWheel, pid::FxfCutoff, oct (1.5f))
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, level (B), 0.25f)
        .macro (1, "RATTLE").mod (M::Macro2, pid::DistDrive, 0.25f).mod (M::Macro2, pid::DistLevel, 0.08f)
        .macro (2, "SINK").mod (M::Macro3, envP (1, EnvP::Attack), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.35f)
        .tags ({ "electro", "hip-hop", "trap", "sub", "deep", "long", "gritty", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Hop Sub", "A short, round sub for Jersey club bounce that flicks up toward an octave on hard hits and lands back on its note: a sine and a triangle octave, warmed by a tube. Play soft for a plain sub and dig in where the bass should hop; notes played apart stay clean. M1 tone, M2 flick, M3 length, M4 knock; the harder the hit the higher it flicks, and the mod wheel lengthens it.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .e (1, EnvP::Delay, 0.03f).env (1, 0.006f, 0.06f, 0.0f, 0.03f)
        .mod (M::Env2, pitch (A), st (12.0f), M::Velocity).mod (M::Env2, pitch (B), st (12.0f), M::Velocity)
        .env (2, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env3, pitch (A), st (5.0f)).mod (M::Env3, pitch (B), st (5.0f))
        .filter (0, FT::LP24, 1800.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.0008f, 0.38f, 0.0f, 0.1f).envShape (0, 0.0f, -0.2f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.3f, 0.55f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (B), 0.2f)
        .macro (1, "FLICK").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (2, EnvP::Decay), 0.08f)
        .tags ({ "house", "hip-hop", "sub", "punchy", "short", "warm", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Wobbly Slap", "A slapping bass for hyphy and Bay club rap: a square through a formant filter that wobbles between vowels in sixteenths, over a clean sine an octave down that holds the floor. Play short, bouncing notes; the wobble locks to the song's tempo and starts again with each note. M1 tone, M2 wobble, M3 length, M4 sub; hard notes slap harder, and the mod wheel deepens the wobble.")
        .wave (A, "Square", 0.0f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1).phase (B, 0.0f, 0.0f).direct (B)
        .filter (0, FT::Formant, 1000.0f, 0.5f, 0.2f).morph (0, 0.4f)
        .lfo (0, LfoShape::triangle(), Sixteenth, LfoMode::Trigger).mod (M::Lfo1, morphOf (0), 0.3f)
        .env (1, 0.0f, 0.08f, 0.0f, 0.05f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.7f, 0.55f, 0.15f)
        .mono (0.0f, false)
        .transient (0.4f, 0.0f, 0.5f)
        .dist (DistType::SoftClip, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.1f).mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, morphOf (0), 0.3f, M::Lfo1)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "WOBBLE").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.15f)
        .tags ({ "hip-hop", "electro", "rhythmic", "punchy", "hollow", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Stutter Sub", "A skittering sub for footwork: hold a note and it retriggers in sixteenth triplets, each hit after the first left to chance by the step sequencer, so the low end stutters and never repeats quite the same. Hold the root under the drums; it locks to the song's tempo. M1 tone, M2 drive, M3 length, M4 sub; hard notes are brighter, and the mod wheel shortens every hit.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.0f, true)
        .seq (0, { 1, -1, 1, -1, 1, -1,  1, -1, 1, -1, 1, -1,  1, -1, 1, -1, 1, -1,  1, -1, 1, -1, 1, -1 }, ThirtySecondT, SeqMode::Trigger)
        .seqChance (0, { 1, 1, 0.55f, 1, 0.8f, 1,  0.9f, 1, 0.45f, 1, 0.7f, 1,  1, 1, 0.6f, 1, 0.35f, 1,  0.85f, 1, 0.5f, 1, 0.75f, 1 })
        .lfo (0, hit (0.5f), SixteenthT, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f, M::Seq1)
        .filter (0, FT::LP24, 1500.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.001f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, lfoRate (0), rateX2)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (B), 0.2f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, seqParam (0, SeqP::Swing), 0.4f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.35f)
        .tags ({ "house", "hip-hop", "rhythmic", "sub", "deep", "glitchy", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Drums: four hits from soft to hard on the audition page
    // =========================================================================================
    b.add ("Drums", "Spring Squeak", "A rubbery squeak to fill the gaps in a Jersey club or bounce beat: the Rubber table chirps up and back down, its partial bending with it, under a quick FM bite through a band-pass, over the Rubber Squeak sample's real friction and a short sine thump beneath. It follows the key, so a run of notes squeaks a little figure. M1 tone, M2 squeak, M3 length, M4 room; hard hits bite brighter.")
        .wave (A, "Rubber", 0.0f, 0.8f).tune (A, 1).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.12f)
        .sample (C, "Rubber Squeak", 0.55f).tune (C, 1, 4)
        .sub (SubShape::Sine, -1, 0.35f, true)
        .lfoHz (0, LfoShape::triangle(), 6.0f, LfoMode::OneShot)
        .modUni (M::Lfo1, pitch (A), st (7.0f)).modUni (M::Lfo1, pos (A), 1.0f).modUni (M::Lfo1, cut (0), oct (0.8f))
        .filter (0, FT::BP24, 1400.0f, 0.45f, 0.0f, 0.8f)
        .e (0, EnvP::Hold, 0.03f).env (0, 0.002f, 0.2f, 0.0f, 0.08f).envShape (0, 0.0f, 0.4f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.6f, 1.0f)
        .transient (-0.3f, 0.6f, 0.5f)
        .mod (M::Velocity, xmodOf (A), 0.2f).mod (M::Velocity, level (C), 0.2f)
        .reverb (0.0f, 0.7f, 0.3f).reverbTone (300.0f, 9000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "SQUEAK").mod (M::Macro2, level (C), 0.3f).mod (M::Macro2, xmodOf (A), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.05f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "house", "hip-hop", "percussive", "short", "organic", "bright", "sample", "wavetable", "fm", "velocity", "mono" });

    b.add ("Drums", "Choppy Kick", "A short, hard kick for fast footwork and club kick patterns: the two kick samples stacked and cut to about 120 ms, pushed by the Transient effect and a tube, over a fixed sine at 55 Hz for weight. Every key plays the same drum, so rolls stay tight. M1 punch, M2 drive, M3 length, M4 room; hard hits drive harder.")
        .sample (A, "Kick", 1.0f).fixedPitch (A)
        .sample (B, "Kick Punch", 0.6f).fixedPitch (B)
        .wave (C, "Sine", 0.0f, 0.7f).fixedPitch (C).tune (C, -2, -3).phase (C, 0.0f, 0.0f)
        .env (1, 0.0f, 0.03f, 0.0f, 0.03f).mod (M::Env2, pitch (C), st (12.0f))
        .filter (0, FT::LP12, 9000.0f, 0.05f)
        .env (0, 0.0005f, 0.12f, 0.0f, 0.04f).envShape (0, 0.0f, 0.35f, -0.3f)
        .mono (0.0f, false)
        .transient (0.5f, 0.1f, 0.4f)
        .dist (DistType::Tube, 0.4f, 0.7f)
        .eq (2.5f, -2.0f, 0.0f, 380.0f, 70.0f)
        .mod (M::Velocity, pid::DistDrive, 0.3f).mod (M::Velocity, level (B), 0.2f)
        .reverb (0.0f, 0.6f, 0.25f).reverbTone (300.0f, 8000.0f, 20.0f)
        .macro (0, "PUNCH").mod (M::Macro1, pid::TransAttack, 0.2f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pid::DistLevel, 0.06f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "house", "hip-hop", "electro", "punchy", "percussive", "short", "aggressive", "dry", "sample", "wavetable", "velocity", "mono" });

    b.add ("Drums", "Snap Stack", "A thick, layered snap for bounce and crunk: the Clap sample, a burst of noise on its front and a copy 3 ms behind it, held a moment and clipped hard, so it lands wide and heavy. Every key plays the same drum. M1 tone, M2 burst, M3 length, M4 room; hard hits are louder and brighter.")
        .sample (A, "Clap", 0.95f).fixedPitch (A)
        .noise (NoiseType::White, 0.0f, 0.1f)
        .env (2, 0.0f, 0.04f, 0.0f, 0.03f).mod (M::Env3, pid::NoiseLevel, 0.55f)
        .filter (0, FT::HP12, 350.0f, 0.1f)
        .filter (1, FT::LP12, 11000.0f, 0.05f)
        .e (0, EnvP::Hold, 0.05f).env (0, 0.0005f, 0.3f, 0.0f, 0.1f).envShape (0, 0.0f, 0.5f, -0.3f)
        .mono (0.0f, false)
        .delayMs (3.0f, 0.0f, 0.4f, DelayMode::Wide)
        .dist (DistType::HardClip, 0.9f, 1.0f)
        .transient (-0.5f, 0.8f, 0.5f)
        .mod (M::Velocity, cut (1), oct (0.8f)).mod (M::Velocity, pid::NoiseLevel, 0.15f, M::Env3)
        .reverb (0.0f, 0.7f, 0.3f).reverbTone (300.0f, 9000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "BURST").mod (M::Macro2, envP (2, EnvP::Decay), 0.05f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "trap", "percussive", "punchy", "wide", "short", "sample", "velocity", "mono" });

    b.add ("Drums", "Skitter Tom", "A very short, tight tom for footwork rolls: the high tom sample cut quick and clipped hard, its pitch landing up to two semitones higher or lower on every hit, so a fast run skitters instead of machine-gunning. Every key plays the same drum. M1 tone, M2 scatter, M3 length, M4 room; hard hits are brighter.")
        .sample (A, "Tom High", 1.0f).fixedPitch (A)
        .modBi (M::Random, pitch (A), st (2.0f))
        .filter (0, FT::LP12, 7000.0f, 0.1f)
        .e (0, EnvP::Hold, 0.03f).env (0, 0.0005f, 0.18f, 0.0f, 0.05f).envShape (0, 0.0f, 0.4f, -0.3f)
        .mono (0.0f, false)
        .transient (0.0f, 0.5f, 0.4f)
        .dist (DistType::HardClip, 0.5f, 1.0f)
        .eq (2.0f, 0.0f, 0.0f, 1000.0f, 150.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .reverb (0.0f, 0.6f, 0.25f).reverbTone (300.0f, 8000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "SCATTER").mod (M::Macro2, pitch (A), st (3.0f), M::Random)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "house", "hip-hop", "percussive", "punchy", "short", "organic", "sample", "velocity", "mono" });

    b.add ("Drums", "Crack Clap", "A bright, cracking clap for Baltimore and Philly club: the Clap sample with a Peak filter lifting 2 kHz, the Snare Crack's edge under it and a hard clip, so it cuts through fast drums. Every key plays the same drum. M1 crack, M2 drive, M3 length, M4 room; hard hits crack harder.")
        .sample (A, "Clap", 1.0f).fixedPitch (A)
        .sample (B, "Snare Crack", 0.35f).fixedPitch (B)
        .filter (0, FT::Peak, 2000.0f, 0.35f).morph (0, 0.2f)
        .filter (1, FT::HP12, 150.0f, 0.1f)
        .e (0, EnvP::Hold, 0.04f).env (0, 0.0005f, 0.3f, 0.0f, 0.1f).envShape (0, 0.0f, 0.4f, -0.3f)
        .mono (0.0f, false)
        .transient (-0.3f, 0.7f, 0.5f)
        .dist (DistType::HardClip, 0.7f, 1.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (0), -0.1f).mod (M::Velocity, level (B), 0.2f)
        .reverb (0.0f, 0.7f, 0.3f).reverbTone (300.0f, 9000.0f, 20.0f)
        .macro (0, "CRACK").mod (M::Macro1, morphOf (0), -0.15f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "house", "hip-hop", "percussive", "bright", "punchy", "short", "sample", "velocity", "mono" });

    b.add ("Drums", "Fast Hat", "A tight, bright hat for ghettotech and fast club patterns: the open hat sample tuned up three semitones, choked at 80 ms and clipped, with tape for body, so sixteenths and thirty-seconds stay crisp. Every key plays the same drum, and a new hit chokes the last. M1 tone, M2 length, M3 choke, M4 room; hard hits are brighter.")
        .sample (A, "Open Hat", 1.0f).fixedPitch (A).tune (A, 0, 3)
        .filter (0, FT::HP12, 350.0f, 0.1f)
        .filter (1, FT::LP12, 13000.0f, 0.05f)
        .e (0, EnvP::Hold, 0.02f).env (0, 0.0005f, 0.08f, 0.0f, 0.03f).envShape (0, 0.0f, 0.5f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::HardClip, 0.6f, 1.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (1), oct (0.8f))
        .reverb (0.0f, 0.6f, 0.25f).reverbTone (400.0f, 10000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.1f)
        .macro (2, "CHOKE").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "electro", "house", "percussive", "bright", "short", "sample", "velocity", "mono" });

    b.add ("Drums", "Hollow Rim", "A rim with a pitch, for bounce and Jersey club fills: the Rim sample rung through a comb filter tuned to the key you play, clipped so it knocks like a hollow block, and a run of notes makes a figure. Hard hits ring longer. M1 tone, M2 ring, M3 length, M4 room.")
        .sample (A, "Rim", 1.0f).fixedPitch (A)
        .filter (0, FT::CombPlus, 261.63f, 0.82f, 0.1f, 1.0f).morph (0, 0.35f).gain (0, 6.0f)
        .filter (1, FT::LP12, 6000.0f, 0.05f)
        .e (0, EnvP::Hold, 0.03f).env (0, 0.0005f, 0.45f, 0.0f, 0.1f).envShape (0, 0.0f, 0.4f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::HardClip, 0.8f, 1.0f)
        .transient (-0.4f, 1.0f, 0.5f)
        .mod (M::Velocity, reso (0), 0.1f)
        .reverb (0.0f, 0.6f, 0.25f).reverbTone (300.0f, 8000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "RING").mod (M::Macro2, reso (0), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "house", "hip-hop", "percussive", "hollow", "short", "sample", "velocity", "mono" });

    // =========================================================================================
    // Sequence: hold a key, a pattern plays over it
    // =========================================================================================
    b.add ("Sequence", "Skeleton Kick", "The bare bones of a Jersey club beat from one held key: a kick-bass, the Kick sample over a sine that drops in, on the first, fifth, ninth, twelfth and fifteenth sixteenths of every bar. Hold the song's root and it bounces with the bar; the arpeggiator strikes each hit afresh. M1 tone, M2 punch, M3 length, M4 sub; hard notes knock harder, and the mod wheel fills the gaps with ghost hits.")
        .sample (A, "Kick", 0.7f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.85f).phase (B, 0.0f, 0.0f)
        .wave (C, "Triangle", 0.0f, 0.22f).tune (C, 1).phase (C, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.0f, true)
        .env (1, 0.0f, 0.04f, 0.0f, 0.03f).mod (M::Env2, pitch (B), st (7.0f)).mod (M::Env2, pitch (C), st (7.0f))
        .filter (0, FT::LP24, 3000.0f, 0.1f)
        .env (0, 0.0005f, 0.24f, 0.0f, 0.08f).envShape (0, 0.0f, -0.2f, -0.3f)
        .arp (ArpMode::Up, Sixteenth, 0.9f, 1)
        .seq (0, { 1, -1, -1, -1,  1, -1, -1, -1,  1, -1, -1, 1,  -1, -1, 1, -1 }, Sixteenth, SeqMode::Free)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .lfo (1, LfoShape::sine(), Bar1, LfoMode::Free).mod (M::ModWheel, pid::AmpLevel, 0.25f, M::Lfo2)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.35f, 0.6f)
        .transient (0.3f, -0.1f, 0.5f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .mod (M::Velocity, level (A), 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "PUNCH").mod (M::Macro2, pid::TransAttack, 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.35f)
        .tags ({ "house", "hip-hop", "rhythmic", "punchy", "sub", "dry", "sample", "sequencer", "arp", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Triplet Hats", "Crisp hats in eighth-note triplets for crunk, bounce and trap, from one held key: filtered noise ticks over a short, woody tick, the second sequencer accenting the first of every three and lifting a few in between, and the hats closing a little over every two bars. Hold a key; it follows the song's tempo. M1 tone, M2 length, M3 swing, M4 room; hard notes are brighter, and the mod wheel darkens the hats.")
        .wave (A, "Triangle", 0.0f, 1.0f).fixedPitch (A).tune (A, 2).direct (A).phase (A, 0.0f, 1.0f)
        .noise (NoiseType::White, 0.6f, 0.0f)
        .filter (0, FT::HP24, 11000.0f, 0.2f)
        .filter (1, FT::LP12, 15000.0f, 0.05f).gain (1, 6.0f)
        .seq (1, { 1, -0.5f, -0.2f,  0.6f, -0.5f, 0.1f,  0.9f, -0.5f, -0.2f,  0.6f, 0.2f, 0.4f }, EighthT, SeqMode::Trigger)
        .lfo (0, hit (0.85f), EighthT, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f, M::Seq2)
        .mod (M::Seq2, cut (0), -oct (1.5f))
        .lfo (1, LfoShape::sawDown(), Bars2, LfoMode::Trigger).modUni (M::Lfo2, cut (0), oct (1.0f))
        .env (0, 0.0005f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f, false)
        .tape (0.0f, 0.0f, 0.1f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), -oct (0.4f))
        .mod (M::ModWheel, cut (1), -oct (1.2f))
        .drift (2)
        .reverb (0.0f, 0.7f, 0.3f).reverbTone (400.0f, 10000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), -oct (0.6f))
        .macro (1, "LENGTH").mod (M::Macro2, lfoRate (0), -rateX2)
        .macro (2, "SWING").mod (M::Macro3, seqParam (1, SeqP::Swing), 0.3f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "trap", "rhythmic", "percussive", "bright", "short", "noisy", "sequencer", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Chop Rhythm", "A chopped vocal rhythm for footwork and juke: a vowel tone through a formant filter, gated in sixteenths with its vowel changing on every step, and now and then a slice repeated by the Stutter effect. Hold one key, or a note of the chord; the pattern locks to the song's tempo and has no tune of its own. M1 vowel, M2 stutter, M3 length, M4 room; hard notes are brighter, and the mod wheel opens the formants.")
        .wave (A, "Vowels", 0.3f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, -1).phase (B, 0.0f, 0.0f).direct (B)
        .filter (0, FT::Formant, 1000.0f, 0.6f, 0.15f).morph (0, 0.3f)
        .seq (0, { 1, -1, 1, 1,  -1, 1, -1, 1,  1, -1, -1, 1,  -1, 1, 1, -1 }, Sixteenth, SeqMode::Trigger)
        .lfo (0, hit (0.35f), Sixteenth, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f, M::Seq1)
        .seq (1, { -0.6f, 0.2f, 0.8f, -0.2f,  0.5f, -0.8f, 0.0f, 0.6f }, Sixteenth, SeqMode::Trigger)
        .mod (M::Seq2, morphOf (0), 0.25f).mod (M::Seq2, pos (A), 0.2f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.15f)
        .mono (0.0f, false)
        .stutter (Sixteenth, 0.35f, 4, 0.3f, 0.0f, 1.0f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .fxFilter (FT::LP12, 6000.0f, 0.05f)
        .mod (M::Velocity, cut (0), oct (0.4f))
        .mod (M::ModWheel, cut (0), oct (0.6f))
        .drift (2)
        .reverb (0.0f, 0.7f, 0.3f).reverbTone (300.0f, 9000.0f, 20.0f)
        .macro (0, "VOWEL").mod (M::Macro1, morphOf (0), 0.4f)
        .macro (1, "STUTTER").mod (M::Macro2, pid::StutChance, 0.5f)
        .macro (2, "LENGTH").mod (M::Macro3, lfoParam (0, LfoP::Smooth), 0.6f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "house", "hip-hop", "rhythmic", "glitchy", "hollow", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Clap Roll", "A clap roll for Jersey club and bounce builds: hold a key and noise claps, three quick slaps each over a short thump, run in sixteenths; raise the mod wheel and the gaps fill until they roll in thirty-seconds. Hold a key; it follows the song's tempo. M1 tone, M2 slap, M3 flam, M4 room; hard notes are louder and brighter.")
        .wave (A, "Triangle", 0.0f, 0.65f).fixedPitch (A).tune (A, -1, 7).direct (A).phase (A, 0.0f, 0.0f)
        .noise (NoiseType::White, 1.0f, 0.0f, false, 0.0f)
        .filter (0, FT::BP12, 1100.0f, 0.45f)
        .filter (1, FT::HP12, 300.0f, 0.1f).gain (1, 6.0f)
        .seq (0, { 1, -1 }, ThirtySecond, SeqMode::Trigger)
        .lfo (0, slaps(), ThirtySecond, LfoMode::Trigger)
        .lfo (1, slaps(), ThirtySecond, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 0.8f, M::Seq1).modUni (M::Lfo2, pid::AmpLevel, 0.7f, M::ModWheel)
        .env (0, 0.0005f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::HardClip, 0.6f, 1.0f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .drift (2)
        .reverb (0.0f, 0.7f, 0.3f).reverbTone (300.0f, 9000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.7f))
        .macro (1, "SLAP").mod (M::Macro2, reso (0), 0.25f)
        .macro (2, "FLAM").mod (M::Macro3, seqParam (0, SeqP::Swing), 0.25f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "house", "hip-hop", "rhythmic", "percussive", "noisy", "sequencer", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // FX
    // =========================================================================================
    b.add ("FX", "Scratch Cut", "A turntable-style scratch for ghettotech, Miami bass and club rap: a saw and noise pushed back and forth in pitch several times a second while a cutting gate chops them, short and dry. Play it one note at a time as a fill; the key sets the pitch it scratches around. M1 tone, M2 speed, M3 length, M4 room.")
        .wave (A, "Saw", 0.0f, 0.6f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.35f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .noise (NoiseType::Pink, 0.45f, 0.2f)
        .filter (0, FT::BP12, 1400.0f, 0.4f, 0.1f, 0.5f)
        .lfoHz (0, LfoShape::triangle(), 7.0f, LfoMode::Trigger).lfoPhase (0, 0.25f)
        .mod (M::Lfo1, pitch (A), st (12.0f)).mod (M::Lfo1, pitch (B), st (12.0f)).mod (M::Lfo1, cut (0), oct (1.2f))
        .env (0, 0.001f, 0.4f, 0.0f, 0.06f)
        .mono (0.0f, false)
        .tremoloHz (14.0f, 0.85f, 1.0f)
        .tape (0.25f, 0.2f, 0.3f, 0.0f, 0.2f)
        .dist (DistType::Tube, 0.3f, 0.5f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .reverb (0.0f, 0.6f, 0.25f).reverbTone (300.0f, 8000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2).mod (M::Macro2, pid::TremRate, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "electro", "hip-hop", "noisy", "gritty", "short", "rhythmic", "wavetable", "velocity", "mono" });

    b.add ("FX", "Trill Call", "A two-tone whistle trill for bounce and hyphy calls: a breathy sine flipping between two notes a minor third apart thirty times a second, warbling like a whistle blown hard. Play it one note at a time, held as long as the call should last. M1 tone, M2 trill, M3 length, M4 room.")
        .wave (A, "Sine", 0.0f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.25f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .noise (NoiseType::White, 0.08f, 0.3f)
        .lfoHz (0, LfoShape::square(), 30.0f, LfoMode::Trigger)
        .modUni (M::Lfo1, pitch (A), st (3.0f)).modUni (M::Lfo1, pitch (B), st (3.0f))
        .env (1, 0.0f, 0.08f, 0.0f, 0.05f).mod (M::Env2, pitch (A), -st (2.0f)).mod (M::Env2, pitch (B), -st (2.0f))
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.008f, 0.8f, 0.75f, 0.1f)
        .mono (0.0f, false)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, pid::NoiseLevel, 0.08f)
        .reverb (0.0f, 0.7f, 0.3f).reverbTone (300.0f, 9000.0f, 25.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "TRILL").mod (M::Macro2, lfoRate (0), -rateX2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "electro", "bright", "airy", "wavetable", "velocity", "mono" });

    b.add ("FX", "Rewind Spin", "A spin-back for club rap and Miami bass: a thick saw stack and noise race up in pitch, then plunge down past where they started as if the record were dragged back, on worn tape. Play it one note at a time, where the track stops and starts again. M1 tone, M2 spin, M3 length, M4 room.")
        .wave (A, "Saw", 0.0f, 0.8f).unison (A, 3, 0.15f, 0.6f, 0.7f).phase (A, 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .noise (NoiseType::Pink, 0.2f, 0.2f)
        .lfoHz (0, spinBack(), 1.1f, LfoMode::OneShot)
        .modBi (M::Lfo1, pitch (A), st (24.0f)).modBi (M::Lfo1, pitch (B), st (24.0f)).modBi (M::Lfo1, cut (0), oct (2.0f))
        .filter (0, FT::LP12, 3000.0f, 0.15f, 0.0f, 0.5f)
        .env (0, 0.004f, 0.9f, 0.0f, 0.08f)
        .mono (0.0f, false)
        .tape (0.6f, 0.3f, 0.4f, 0.08f, 0.4f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .reverb (0.0f, 0.8f, 0.3f).reverbTone (300.0f, 8000.0f, 25.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SPIN").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.06f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "electro", "vintage", "noisy", "wavetable", "unison", "velocity", "mono" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "Comb Squeal", "A rubbery, squealing lead for hyphy and Jersey club: the Rubber table screams through a comb filter tuned to each note, scooping up into it from three semitones below, over a clean sine an octave down. Play short, high phrases and overlap notes to slide between them; on an MPE controller, bend a note by hand and slide up the key to stretch it. M1 tone, M2 scream, M3 length, M4 space; hard notes scream harder, aftertouch stretches the rubber, and the mod wheel adds vibrato.")
        .wave (A, "Rubber", 0.3f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1).phase (B, 0.0f, 0.0f).direct (B)
        .filter (0, FT::CombPlus, 261.63f, 0.8f, 0.1f, 1.0f).morph (0, 0.4f)
        .filter (1, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.0f, 0.06f, 0.0f, 0.05f).mod (M::Env2, pitch (A), -st (3.0f)).mod (M::Env2, pitch (B), -st (3.0f))
        .env (0, 0.003f, 0.5f, 0.8f, 0.18f)
        .mono (0.06f, true, true)
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, reso (0), 0.1f)
        .mod (M::Aftertouch, pos (A), 0.5f)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, pos (A), 0.4f)
        .wheelVibrato (20.0f, 5.5f)
        .drift (2)
        .delay (EighthD, 0.0f, 0.0f).reverb (0.0f, 1.2f, 0.4f).reverbTone (250.0f, 8000.0f, 30.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.2f))
        .macro (1, "SCREAM").mod (M::Macro2, reso (0), 0.08f).mod (M::Macro2, pos (A), 0.3f).mod (M::Macro2, filterParam (0, FltP::Level), 0.06f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.15f).mod (M::Macro4, pid::DelayFb, 0.3f).mod (M::Macro4, pid::ReverbMix, 0.12f)
        .tags ({ "hip-hop", "house", "bright", "aggressive", "hollow", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel", "mpe", "mono" });

    b.add ("Lead", "Bleat Lead", "A nasal, bleating lead for footwork's chopped melodic stabs: a saw through a formant filter stuck between vowels, shaken by a nine-times-a-second tremolo, over a sine an octave down. Play short stabs and repeated notes; it bleats on everything you hold, and on an MPE controller sliding up the key moves the vowel. M1 vowel, M2 bleat, M3 length, M4 space; hard notes are brighter, aftertouch quickens the bleat, and the mod wheel deepens it.")
        .wave (A, "Saw", 0.0f, 0.7f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, -1).phase (B, 0.0f, 0.0f).direct (B)
        .filter (0, FT::Formant, 1100.0f, 0.55f, 0.15f).morph (0, 0.55f)
        .filter (1, FT::LP12, 5500.0f, 0.1f, 0.0f, 0.3f)
        .tremoloHz (9.0f, 0.55f, 0.3f)
        .env (0, 0.003f, 0.4f, 0.85f, 0.15f)
        .mono (0.04f, true, true)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::ModWheel, pid::TremDepth, 0.3f)
        .mod (M::Aftertouch, pid::TremRate, 0.08f)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, morphOf (0), 0.3f)
        .drift (2)
        .delay (Eighth, 0.0f, 0.0f).reverb (0.0f, 1.2f, 0.4f).reverbTone (250.0f, 8000.0f, 30.0f)
        .macro (0, "VOWEL").mod (M::Macro1, morphOf (0), 0.35f)
        .macro (1, "BLEAT").mod (M::Macro2, pid::TremRate, 0.1f).mod (M::Macro2, pid::TremDepth, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.15f).mod (M::Macro4, pid::DelayFb, 0.3f).mod (M::Macro4, pid::ReverbMix, 0.12f)
        .tags ({ "house", "hip-hop", "hollow", "rhythmic", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mpe", "mono" });

    b.add ("Lead", "Chirp Lead", "A zapping lead for Miami bass and electro: every note chirps up from an octave below in 25 ms before it settles, a square and a saw under a filter that snaps shut, over a sine an octave down. Play short, punchy notes; each one zaps on its own. M1 tone, M2 chirp, M3 length, M4 space; hard notes are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Square", 0.0f, 0.6f).phase (A, 0.0f, 0.0f)
        .wave (C, "Saw", 0.0f, 0.4f).tune (C, 0, 0, 7.0f).phase (C, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.025f, 0.0f, 0.02f).envShape (1, 0.0f, -0.3f, 0.0f)
        .mod (M::Env2, pitch (A), -st (12.0f)).mod (M::Env2, pitch (B), -st (12.0f)).mod (M::Env2, pitch (C), -st (12.0f))
        .filter (0, FT::LP24, 2200.0f, 0.2f, 0.1f, 0.5f)
        .env (2, 0.0f, 0.3f, 0.2f, 0.2f).mod (M::Env3, cut (0), oct (2.0f))
        .env (0, 0.002f, 0.4f, 0.75f, 0.15f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .wheelVibrato (18.0f, 5.5f)
        .drift (2)
        .delay (EighthD, 0.0f, 0.0f).reverb (0.0f, 1.2f, 0.4f).reverbTone (250.0f, 8000.0f, 30.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "CHIRP").mod (M::Macro2, envP (1, EnvP::Decay), 0.05f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.15f).mod (M::Macro4, pid::DelayFb, 0.3f).mod (M::Macro4, pid::ReverbMix, 0.12f)
        .tags ({ "electro", "hip-hop", "bright", "punchy", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Vocal
    // =========================================================================================
    b.add ("Vocal", "Hey Hit", "A shouted \"hey\" for crunk, bounce and club rap, made with no recording: breath noise and a glottal tone through an \"eh\" formant, the pitch falling fast from the top of the shout. Tap it for a short shout, hold it for a long one; it follows the key. M1 vowel, M2 breath, M3 length, M4 room; hard hits shout brighter.")
        .wave (A, "Glottal", 0.4f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.3f).phase (B, 0.0f, 0.0f).direct (B)
        .noise (NoiseType::White, 0.35f, 0.3f)
        .filter (0, FT::Formant, 1000.0f, 0.55f, 0.2f).morph (0, 0.25f)
        .env (1, 0.0f, 0.14f, 0.0f, 0.1f).envShape (1, 0.0f, -0.3f, 0.0f)
        .mod (M::Env2, pitch (A), st (5.0f)).mod (M::Env2, pitch (B), st (5.0f))
        .env (0, 0.004f, 0.25f, 0.62f, 0.15f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.35f, 0.5f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (0.4f)).mod (M::Velocity, pid::NoiseLevel, 0.1f)
        .drift (2)
        .reverb (0.0f, 0.8f, 0.35f).reverbTone (250.0f, 8000.0f, 25.0f)
        .macro (0, "VOWEL").mod (M::Macro1, morphOf (0), 0.15f)
        .macro (1, "BREATH").mod (M::Macro2, pid::NoiseLevel, 0.18f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "electro", "punchy", "gritty", "short", "wavetable", "velocity", "mono" });

    b.add ("Vocal", "Chant Stack", "A shouted chant for crunk and club rap hooks: the Choir Aah sample, short and gritty, stacked a fifth up by the Pitch effect and thickened by Hyper, over a sine on the root, with a little breath on the front. Play a note for each shout, or hold a chord of them; it stops soon after you let go. M1 tone, M2 stack, M3 length, M4 room; hard notes shout brighter, and aftertouch opens it.")
        .sample (A, "Choir Aah", 0.85f)
        .wave (B, "Sine", 0.0f, 0.6f).phase (B, 0.0f, 0.0f).direct (B)
        .noise (NoiseType::Pink, 0.0f, 0.3f)
        .env (2, 0.0f, 0.05f, 0.0f, 0.03f).mod (M::Env3, pid::NoiseLevel, 0.3f)
        .filter (0, FT::LP12, 4500.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.008f, 0.3f, 0.8f, 0.2f)
        .dist (DistType::Tube, 0.35f, 0.45f)
        .pitchFx (7, 0.42f, 0.0f, 0.8f, 50.0f)
        .hyper (0.35f, 0.25f, 4, 0.2f)
        .stereo (1.0f, 200.0f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .drift (2)
        .reverb (0.0f, 0.8f, 0.35f).reverbTone (250.0f, 8000.0f, 25.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "STACK").mod (M::Macro2, pid::PitchMix, 0.3f).mod (M::Macro2, pid::HyperDetune, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "trap", "gritty", "wide", "sample", "velocity", "aftertouch" });

    // =========================================================================================
    // Chords
    // =========================================================================================
    b.add ("Chords", "Menace Stab", "A dark, menacing chord stab for crunk, Memphis-leaning club rap and Miami bass: detuned saws and a square under a low-pass that snaps open, a sine on the root for weight, and the whole chord falling three semitones as you let it go. Play short minor chords and let each one drop away. M1 tone, M2 drive, M3 length, M4 fall; hard chords open brighter, and aftertouch opens them further.")
        .wave (A, "Saw", 0.0f, 0.55f).tune (A, 0, -3).unison (A, 3, 0.18f, 0.6f, 0.35f).phase (A, 0.0f, 1.0f)
        .wave (C, "Square", 0.0f, 0.3f).tune (C, 0, -3, 6.0f).phase (C, 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, 0, -3).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.0f, 1.0f, 0.3f).envShape (1, 0.0f, 0.0f, 0.3f)
        .mod (M::Env2, pitch (A), st (3.0f)).mod (M::Env2, pitch (B), st (3.0f)).mod (M::Env2, pitch (C), st (3.0f))
        .filter (0, FT::LP24, 800.0f, 0.2f, 0.15f, 0.4f)
        .env (2, 0.0f, 0.25f, 0.25f, 0.3f).mod (M::Env3, cut (0), oct (2.0f))
        .env (0, 0.002f, 0.35f, 0.45f, 0.3f)
        .dist (DistType::Tube, 0.35f, 0.5f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.15f)
        .macro (3, "FALL").mod (M::Macro4, envP (1, EnvP::Release), 0.15f)
        .tags ({ "hip-hop", "trap", "electro", "dark", "aggressive", "punchy", "dry", "wavetable", "unison", "velocity", "aftertouch" });
}

} // namespace cnoidal::bank
