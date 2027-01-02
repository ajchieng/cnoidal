// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Gloss Pop": pack 19 of docs/presets-500-plan.md. Hyperpop's and bubblegum bass's
// bright, maximal sheen, glitchcore's stutters, digicore's soft side, the pitched-up voices of
// nightcore, maximal idol pop and anime pop, with weight under the shine. It was Plastic Pop in
// the first draft of the plan and was renamed because thin, plasticky sounds are exactly what
// this bank avoids: every sound here is bright but full, with a body layer (a sine, a triangle or
// the sub an octave down) under whatever sparkles, a soft top that keeps the 3-8 kHz band from
// fizzing, and its chirps, squeaks and pitch-ups sitting over a solid low end.
//
// Like every pack made after the plan, each sound is held to the solid, polished and novelty
// checks: it speaks and stops within its category's limits with M3 and M4 at zero, it has drift
// and Tape or Tube for density, a mono low end, and little or no reverb (M4 brings the space).
// Macros follow R8: M1 tone, M2 character, M3 time, M4 space (on basses, SUB or KNOCK).
//
// The brief, one line per sound (role, then what it is made of):
//   Drums   Latex Snap (an FM chirp dropping two octaves, a wet noise snap and a low thump),
//           Bubble Pop (a sine chirping up two octaves into the note, over a soft thump), Tuned
//           Clap (the Clap sample through a comb tuned to the key, in a short room), Metal Splash
//           (a metal cluster and a noise burst swirling through the Shifter, over a thump), Rubber
//           Thud (a thud that bounces up in pitch and falls below it)
//   Pluck   Candy Square (two detuned squares an octave up over a sine, through Tape), Candy
//           Pluck (FM at 2:1 with the Pitch effect an octave up), Liquid Pluck (FM at an uneven
//           ratio bending down into the note, through a phaser), Gummy Pluck (a saw through a
//           Formant filter that snaps open), Candy Ping (a high ping, wide above 300 Hz, over a
//           sine)
//   Lead    Stacked Saw Lead (Gloss Saw in unison, Gloss Saw an octave up and a square two
//           octaves up, with portamento), Squeaky Lead (a saw and a pulse with the formants moved
//           up and an octave-up double), Glitch Lead (each note draws its own chance of stutter
//           and pitch drop: Random to the Stutter effect), Wobble Pop Lead (a wide vibrato and a
//           scoop into every note), Shiny Line (a sine and a square an octave up, tight glide)
//   Bass    Elastic Bass (a sine and the bouncy Donk wave, a spring in the pitch of every note),
//           Crunch Sub (a sine kick-bass with an octave-up crunch from Sine Fold, and long slides),
//           Squishy Bass (the Gloss Saw through a Formant filter that squishes in quarter notes,
//           over a direct sine)
//   Chords  flagged, the owner judges them: Glossy Chords (Gloss Saw in two voices with an
//           octave layer, a triangle on the note and a soft root below it, through Multiband),
//           Sheen Chords (Gloss Saw over a triangle and a soft root, a Gloss Saw top layer on its
//           own filter, and the Shifter moving a copy up 900 Hz so the metal sheen lands on top)
//   Vocal   Helium Voice (the Aah voices with their formants moved up and an octave-up double, over
//           a sine on the note),
//           Doll Voice (a tiny robotic "ah": the Vowels table stepped by Quantize warp through the
//           Vowel effect, over a sine)
//   FX      Confetti Burst (glitter: a random, fast-stepping FM sparkle over a low pop), Glitch
//           Flip (a reverse swell that flips up and stutters), Zip Up (a rising zipper: AM teeth
//           that speed up as the pitch climbs)
//
// The Gloss Saw wavetable (Source/Engine/WavetableFactory.cpp) is made for this pack: a saw
// whose top is softened and lifted in alternating octave-wide bands, bright without fizz.
// Mirrorball (pack 13) uses it too. Three sounds want material Club Rap & Footwork builds (the
// Rubber table, the Rubber Squeak sample): Latex Snap, Rubber Thud and Gummy Pluck are built on
// the closest factory material until the packs meet.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // A spring: down, over the note, back under it, settling. One cycle of LFO in one-shot mode.
    LfoShape springDip()
    {
        LfoShape s;
        s.add (0.0f, 0.5f, -0.3f);
        s.add (0.12f, 0.08f, 0.3f);
        s.add (0.32f, 0.66f, 0.3f);
        s.add (0.52f, 0.42f, 0.3f);
        s.add (0.72f, 0.54f, 0.3f);
        s.add (1.0f, 0.5f);
        return s;
    }
}

void addGlossPop (Bank& b)
{
    b.pack ("Gloss Pop");

    // =========================================================================================
    // Drums: four hits, soft to hard; each with a body under its snap
    // =========================================================================================
    b.add ("Drums", "Latex Snap", "A wet, rubbery snap for hyperpop and glitchy trap: an FM chirp that drops two octaves in a few milliseconds, a short noise snap through a wet resonance, and a low thump under both. Play it on the backbeat or in quick rolls; hard hits snap brighter and chirp harder. M1 tone, M2 snap, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.6f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 0, 5, 50.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .wave (C, "Sine", 0.0f, 0.85f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .noise (NoiseType::White, 0.0f, 0.2f)
        .env (1, 0.0f, 0.03f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (24.0f)).mod (M::Env2, pitch (C), st (12.0f))
        .env (2, 0.0f, 0.06f, 0.0f, 0.03f).mod (M::Env3, xmodOf (A), 0.3f)
        .env (3, 0.0f, 0.025f, 0.0f, 0.02f).mod (M::Env4, pid::NoiseLevel, 0.45f)
        .filter (0, FT::LP24, 6500.0f, 0.1f)
        .filter (1, FT::Peak, 1800.0f, 0.45f).gain (1, 0.0f)
        .env (0, 0.0f, 0.3f, 0.0f, 0.12f).envShape (0, 0.0f, -0.4f, -0.3f)
        .voices (8)
        .transient (0.0f, -0.2f, 0.6f)
        .dist (DistType::SoftClip, 0.6f, 0.8f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .reverb (0.0f, 0.6f, 0.3f, 0.6f).reverbTone (300.0f, 8000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .mod (M::Velocity, pid::NoiseLevel, 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "SNAP").mod (M::Macro2, envP (2, EnvP::Decay), 0.05f).mod (M::Macro2, pid::TransAttack, 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.05f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "hip-hop", "percussive", "punchy", "glitchy", "fm", "wavetable", "velocity" });

    b.add ("Drums", "Bubble Pop", "A round, popping bubble for bubblegum and hyperpop drums: a sine that chirps up two octaves into its note in a few hundredths of a second, a bright triangle an octave over it, and a soft thump under it. Play it as a fill, a top-line percussion part or a tuned hit that follows the key; hard hits pop brighter. M1 tone, M2 chirp, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.75f).tune (A, -2).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.25f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .wave (C, "Sine", 0.0f, 0.7f).tune (C, -2).phase (C, 0.0f, 0.0f)
        .env (1, 0.03f, 0.0f, 1.0f, 0.02f).envShape (1, -0.4f, 0.0f, 0.0f)
        .mod (M::Env2, pitch (A), st (24.0f)).mod (M::Env2, pitch (B), st (24.0f)).mod (M::Env2, pitch (C), st (12.0f))
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.0f, 0.15f, 0.0f, 0.06f).envShape (0, 0.0f, -0.3f, -0.3f)
        .voices (8)
        .transient (0.0f, -0.1f, 0.6f)
        .dist (DistType::SoftClip, 0.5f, 0.7f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .reverb (0.0f, 0.6f, 0.3f, 0.6f).reverbTone (300.0f, 8000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Velocity, level (B), 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (B), 0.2f)
        .macro (1, "CHIRP").mod (M::Macro2, envP (1, EnvP::Attack), 0.04f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.05f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "game", "percussive", "plucky", "short", "wavetable", "velocity" });

    b.add ("Drums", "Tuned Clap", "A clap that rings on the note you play, for hyperpop and pop drums: the Clap sample through a comb tuned to the key, with a sine on the note under it and a short room for body. Play it on the backbeat on the song's root, or move it with the chords; hard hits ring brighter. M1 tone, M2 ring, M3 length, M4 space.")
        .sample (A, "Clap", 1.0f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::CombPlus, 261.63f, 0.75f, 0.0f, 1.0f).morph (0, 0.4f).f (0, FltP::Mix, 0.6f).gain (0, 6.0f)
        .filter (1, FT::LP24, 6000.0f, 0.05f)
        .env (0, 0.0f, 0.4f, 0.0f, 0.15f).envShape (0, 0.0f, -0.3f, -0.3f)
        .voices (8)
        .transient (0.0f, 0.1f, 0.5f)
        .dist (DistType::SoftClip, 0.65f, 0.85f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .eq (0.0f, -1.5f, 0.0f, 350.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.12f, 0.5f, 0.3f, 0.6f).reverbTone (250.0f, 7000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, reso (0), 0.15f)
        .mod (M::Velocity, cut (1), oct (0.8f))
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.5f))
        .macro (1, "RING").mod (M::Macro2, reso (0), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "pop", "hip-hop", "percussive", "metallic", "sample", "wavetable", "velocity" });

    b.add ("Drums", "Metal Splash", "A liquid metal splash for hyperpop and glitchcore: a cluster of metal partials and a noise burst swirling through the Shifter, whose feedback pours the hit up and around, over a low thump. Play it as a crash on the one, or as a fill; hard hits splash brighter. M1 tone, M2 swirl, M3 length, M4 space.")
        .wave (A, "Metal Cluster", 0.4f, 0.45f)
        .wave (B, "Sine", 0.0f, 0.75f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .noise (NoiseType::White, 0.0f, 0.1f)
        .env (1, 0.0f, 0.03f, 0.0f, 0.02f).mod (M::Env2, pitch (B), st (12.0f))
        .env (2, 0.0f, 0.14f, 0.0f, 0.1f).mod (M::Env3, pid::NoiseLevel, 0.5f)
        .filter (0, FT::LP24, 8000.0f, 0.1f)
        .env (3, 0.0f, 0.3f, 0.0f, 0.2f).mod (M::Env4, cut (0), oct (0.8f))
        .env (0, 0.0f, 0.45f, 0.0f, 0.25f).envShape (0, 0.0f, -0.4f, -0.3f)
        .voices (8)
        .shifter (ShiftMode::Shift, 140.0f, 0.55f, 0.0f, 0.5f)
        .transient (0.0f, -0.1f, 0.5f)
        .dist (DistType::SoftClip, 0.6f, 0.8f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .reverb (0.0f, 0.7f, 0.4f, 0.6f).reverbTone (300.0f, 8000.0f, 20.0f)
        .stereo (1.25f, 200.0f)
        .mod (M::Velocity, pid::NoiseLevel, 0.15f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "SWIRL").mod (M::Macro2, pid::ShiftFb, 0.15f).mod (M::Macro2, pid::ShiftFreq, 0.05f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.16f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "experimental", "metallic", "percussive", "glitchy", "wavetable", "velocity" });

    b.add ("Drums", "Rubber Thud", "A bouncy rubber thud for bubblegum bass and hyperpop: a round low hit that springs up in pitch and falls back past its note, with a soft octave over it and a knock at the front. Play it on the bass notes as a bouncing accent, or as a fill that climbs with the key; hard hits bounce brighter. M1 tone, M2 bounce, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.8f).tune (A, -1).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.25f).phase (B, 0.0f, 0.0f)
        .wave (C, "Donk", 0.4f, 0.3f).tune (C, -1)
        .env (1, 0.012f, 0.09f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (9.0f)).mod (M::Env2, pitch (B), st (9.0f)).mod (M::Env2, pitch (C), st (9.0f))
        .env (2, 0.0f, 0.22f, 0.0f, 0.1f).mod (M::Env3, pitch (A), -st (5.0f)).mod (M::Env3, pitch (B), -st (5.0f)).mod (M::Env3, pitch (C), -st (5.0f))
        .filter (0, FT::LP24, 1800.0f, 0.15f, 0.0f, 0.3f)
        .env (3, 0.0f, 0.12f, 0.0f, 0.08f).mod (M::Env4, cut (0), oct (1.5f))
        .env (0, 0.0f, 0.28f, 0.0f, 0.12f).envShape (0, 0.0f, -0.3f, -0.3f)
        .voices (8)
        .transient (0.3f, -0.1f, 0.5f)
        .dist (DistType::SoftClip, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .reverb (0.0f, 0.6f, 0.3f, 0.6f).reverbTone (300.0f, 8000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, envP (3, EnvP::Decay), 0.05f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BOUNCE").mod (M::Macro2, envP (1, EnvP::Decay), 0.06f).mod (M::Macro2, envP (2, EnvP::Decay), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.16f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "hip-hop", "percussive", "punchy", "deep", "wavetable", "velocity" });

    // =========================================================================================
    // Plucks: speak within 10 ms, stop within 1.2 s
    // =========================================================================================
    b.add ("Pluck", "Candy Square", "A bright square pluck with body, for hyperpop and bubblegum: two squares a few cents apart an octave up, over a sine on the note, through a filter that snaps shut and warm tape. Play it high for sugary top lines or in chords; hard notes are brighter. M1 tone, M2 detune, M3 length, M4 space.")
        .wave (A, "Square", 0.0f, 0.42f).tune (A, 1, 0, 6.0f).pan (A, -0.35f)
        .wave (B, "Square", 0.0f, 0.42f).tune (B, 1, 0, -6.0f).pan (B, 0.35f)
        .wave (C, "Sine", 0.0f, 0.6f).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP24, 1800.0f, 0.15f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.22f, 0.15f, 0.2f).mod (M::Env2, cut (0), oct (1.6f))
        .env (0, 0.001f, 0.6f, 0.0f, 0.2f)
        .voices (8)
        .tape (0.08f, 0.05f, 0.45f, 0.0f, 0.3f)
        .chorus (0.15f, 0.4f, 0.3f)
        .eq (0.0f, -1.5f, -1.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .delay (EighthD, 0.25f, 0.08f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DETUNE").mod (M::Macro2, fine (B), -ct (14.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f).mod (M::Macro3, envP (0, EnvP::Release), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "pop", "bright", "plucky", "wide", "wavetable", "velocity" });

    b.add ("Pluck", "Candy Pluck", "A sugary, bright FM pluck for hyperpop and anime pop: a sine struck at two to one whose sparkle fades fast, a triangle an octave below, and the Pitch effect adding a glassy double an octave up. Play quick top lines and arpeggios high on the keyboard; hard notes strike brighter. M1 tone, M2 octave, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.65f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.03f)
        .env (1, 0.0f, 0.28f, 0.05f, 0.2f).mod (M::Env2, xmodOf (A), 0.2f)
        .wave (C, "Triangle", 0.0f, 0.4f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP12, 5500.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.001f, 0.55f, 0.0f, 0.2f)
        .voices (8)
        .pitchFx (12, 0.28f, 0.0f, 0.55f, 40.0f)
        .tape (0.03f, 0.03f, 0.35f, 0.0f, 0.25f)
        .chorus (0.18f, 0.35f, 0.3f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.1f).mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "OCTAVE").mod (M::Macro2, pid::PitchMix, 0.3f).mod (M::Macro2, level (C), -0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "bright", "glassy", "plucky", "fm", "wavetable", "velocity" });

    b.add ("Pluck", "Liquid Pluck", "A liquid, metallic pluck for hyperpop and glitchcore: FM at an uneven ratio that bends down into its note, over a sine an octave below, through a slow phaser that keeps it flowing. Play short top lines and off-beat stabs; hard notes bend further and strike brighter. M1 tone, M2 bend, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.6f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 9, 50.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.04f)
        .env (2, 0.0f, 0.35f, 0.08f, 0.2f).mod (M::Env3, xmodOf (A), 0.16f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (3.0f)).mod (M::Env2, pitch (B), st (3.0f)).mod (M::Env2, pitch (C), st (1.0f))
        .filter (0, FT::LP24, 4500.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.001f, 0.7f, 0.0f, 0.22f)
        .voices (8)
        .phaser (0.3f, 0.35f, 0.5f, 1600.0f, 0.35f, 0.5f)
        .tape (0.03f, 0.03f, 0.35f, 0.0f, 0.25f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.1f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.04f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.1f).mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "BEND").mod (M::Macro2, envP (1, EnvP::Decay), 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "experimental", "metallic", "plucky", "fm", "wavetable", "velocity" });

    b.add ("Pluck", "Gummy Pluck", "A rubbery, chewy pluck for bubblegum bass and hyperpop: a soft saw through a Formant filter that snaps open from a closed oo on every note, with a small pitch blip and a sine under it that the filter leaves alone. Play bouncy off-beat lines in the middle of the keyboard; hard notes snap wider. M1 tone, M2 snap, M3 length, M4 space.")
        .wave (A, "Analog Saw", 0.55f, 0.5f).unison (A, 2, 0.05f, 0.6f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.55f).direct (B).phase (B, 0.0f, 0.0f)
        .filter (0, FT::Formant, 700.0f, 0.35f).morph (0, 0.9f)
        .env (1, 0.008f, 0.18f, 0.2f, 0.15f).mod (M::Env2, morphOf (0), -0.6f)
        .env (2, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env3, pitch (A), st (2.0f))
        .filter (1, FT::LP24, 4500.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.001f, 0.45f, 0.0f, 0.18f)
        .voices (8)
        .tape (0.03f, 0.03f, 0.4f, 0.0f, 0.25f)
        .chorus (0.12f, 0.35f, 0.3f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (0), -0.15f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.2f))
        .macro (1, "SNAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.12f).mod (M::Macro2, envP (1, EnvP::Sustain), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "hip-hop", "plucky", "punchy", "unison", "wavetable", "velocity" });

    b.add ("Pluck", "Candy Ping", "A bright, wide ping with a round body, for hyperpop and anime pop: a high ping two octaves up, spread wide above 300 Hz and fading fast, over a sine on the note that stays centred. Play sparkling chords and top lines high on the keyboard; hard notes ping brighter. M1 tone, M2 width, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.15f).tune (A, 2).unison (A, 3, 0.1f, 0.7f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.6f).phase (B, 0.0f, 0.0f)
        .wave (C, "Triangle", 0.0f, 0.2f).tune (C, 1).phase (C, 0.0f, 0.0f)
        .env (1, 0.0f, 0.16f, 0.0f, 0.1f).mod (M::Env2, level (A), 0.5f)
        .filter (0, FT::LP12, 7000.0f, 0.05f)
        .env (0, 0.001f, 0.6f, 0.0f, 0.2f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .chorus (0.15f, 0.35f, 0.3f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.4f, 300.0f)
        .mod (M::Velocity, level (A), 0.2f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, level (C), 0.2f).mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "WIDTH").mod (M::Macro2, pid::StereoWidth, 0.25f).mod (M::Macro2, detuneOf (A), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "bright", "wide", "plucky", "glassy", "unison", "wavetable", "velocity" });

    // =========================================================================================
    // Leads: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Lead", "Stacked Saw Lead", "A huge, glossy lead for hyperpop and maximal pop: the Gloss Saw in unison, the Gloss Saw again an octave up and a soft square two octaves up, with the sub an octave down for weight. Overlap notes to glide between them over about 70 ms; notes played apart start clean. M1 tone, M2 stack, M3 length, M4 space; hard notes are brighter and the mod wheel adds vibrato.")
        .wave (A, "Gloss Saw", 0.35f, 0.45f).unison (A, 5, 0.12f, 0.6f, 0.8f)
        .wave (B, "Gloss Saw", 0.6f, 0.3f).tune (B, 1)
        .wave (C, "Square", 0.0f, 0.1f).tune (C, 2)
        .sub (SubShape::Sine, -1, 0.4f)
        .filter (0, FT::LP24, 3200.0f, 0.12f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.5f, 0.4f, 0.2f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.002f, 1.0f, 0.8f, 0.2f)
        .mono (0.07f, true, true)
        .tape (0.03f, 0.03f, 0.4f, 0.0f, 0.25f)
        .chorus (0.15f, 0.3f, 0.3f)
        .eq (0.0f, -1.5f, -1.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .delay (EighthD, 0.25f, 0.08f)
        .reverb (0.05f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .wheelVibrato (18.0f, 5.6f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "STACK").mod (M::Macro2, level (B), 0.2f).mod (M::Macro2, level (C), 0.12f).mod (M::Macro2, level (A), -0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "pop", "bright", "wide", "unison", "glide", "mono", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Squeaky Lead", "A pitched-up, squeaky lead for nightcore and hyperpop top lines: a saw and a narrow pulse with their formants moved up by the Vowel effect, an octave-up double from the Pitch effect, and the sub an octave down so it never turns thin. Play fast, high melodies; overlapping notes slide quickly. M1 tone, M2 squeak, M3 length, M4 space; hard notes squeak brighter and the mod wheel adds vibrato.")
        .wave (A, "Analog Saw", 0.6f, 0.62f)
        .wave (B, "Pulse Width", 0.35f, 0.35f)
        .sub (SubShape::Sine, -1, 0.42f)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.3f, 0.5f, 0.2f).mod (M::Env2, cut (0), oct (0.6f))
        .env (0, 0.002f, 0.8f, 0.85f, 0.18f)
        .mono (0.04f, true, true)
        .vowel (1.0f, 0.55f, 6.0f, 0.5f, 0.0f, 0.0f, 0.55f)
        .pitchFx (12, 0.3f, 0.0f, 0.6f, 40.0f)
        .tape (0.03f, 0.03f, 0.35f, 0.0f, 0.25f)
        .chorus (0.12f, 0.35f, 0.3f)
        .reverb (0.05f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pid::VowelShift, 0.08f)
        .wheelVibrato (20.0f, 6.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SQUEAK").mod (M::Macro2, pid::VowelShift, 0.12f).mod (M::Macro2, pid::PitchMix, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "pop", "bright", "glitchy", "mono", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Glitch Lead", "A glitching lead for glitchcore and hyperpop: the Gloss Saw over a square an octave down, where every note draws its own chance of stuttering and of its repeats dropping in pitch, so some notes play clean and others break up. Play a melody and let the glitches fall where they will; the mod wheel makes them more likely. M1 tone, M2 glitch, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Gloss Saw", 0.4f, 0.55f).unison (A, 3, 0.08f, 0.6f, 0.6f)
        .wave (B, "Square", 0.0f, 0.36f).tune (B, -1)
        .wave (C, "Sine", 0.0f, 0.36f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP24, 3000.0f, 0.15f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.4f, 0.4f, 0.2f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.002f, 1.0f, 0.8f, 0.18f)
        .mono (0.0f, true, false)
        .stutter (ThirtySecond, 0.0f, 4, 0.2f, 0.0f, 1.0f)
        .mod (M::Random, pid::StutChance, 0.5f)
        .mod (M::Random, pid::StutPitch, 0.5f)
        .tape (0.03f, 0.03f, 0.4f, 0.0f, 0.25f)
        .eq (0.0f, -1.5f, -1.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.05f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, pid::StutChance, 0.4f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "GLITCH").mod (M::Macro2, pid::StutChance, 0.3f).mod (M::Macro2, pid::StutDecay, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "pop", "experimental", "glitchy", "unison", "mono", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Wobble Pop Lead", "A cartoonishly wobbly lead for hyperpop and bubblegum: a soft triangle-to-saw over a sine an octave down, with a wide vibrato from the first moment and a scoop up into every note. Play slow, sung melodies and lean on the pitch wheel, which bends a whole octave, or bend each note on its own with MPE, where sliding up the key brightens it; overlapping notes slide. M1 tone, M2 wobble, M3 length, M4 space; hard notes are brighter and the mod wheel wobbles harder.")
        .wave (A, "Tri to Saw", 0.35f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.05f).mod (M::Env2, pitch (A), -st (3.0f)).mod (M::Env2, pitch (B), -st (3.0f))
        .filter (0, FT::LP12, 3200.0f, 0.12f, 0.0f, 0.4f)
        .env (2, 0.0f, 0.4f, 0.5f, 0.2f).mod (M::Env3, cut (0), oct (0.6f))
        .env (0, 0.003f, 1.0f, 0.85f, 0.2f)
        .mono (0.06f, true, true)
        .bend (12)
        .set (pid::MpeOn, 1.0f)
        .mod (M::Slide, cut (0), oct (1.0f))
        .autoVibrato (55.0f, 6.2f, 0.0f, 0.12f)
        .tape (0.04f, 0.03f, 0.35f, 0.0f, 0.25f)
        .chorus (0.15f, 0.3f, 0.3f)
        .reverb (0.05f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .wheelVibrato (45.0f, 6.8f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "WOBBLE").mod (M::Macro2, lfoRate (2), 0.06f).mod (M::Macro2, envP (1, EnvP::Decay), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (2, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "pop", "bright", "glide", "mono", "wavetable", "velocity", "mod-wheel", "mpe" });

    b.add ("Lead", "Shiny Line", "A clean, bright lead for hyperpop and anime pop: a sine with a soft square an octave over it, a short bright bloom at the start of each note and a tight glide between overlapping notes. Play quick, clear melodies anywhere on the keyboard; it stays round low and shines high. M1 tone, M2 shine, M3 length, M4 space; hard notes are brighter and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.6f).phase (A, 0.0f, 0.0f)
        .wave (B, "Square", 0.0f, 0.16f).tune (B, 1)
        .wave (C, "Triangle", 0.0f, 0.25f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP12, 3500.0f, 0.1f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.5f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (1.0f)).mod (M::Env2, level (B), 0.12f)
        .env (0, 0.002f, 1.0f, 0.85f, 0.18f)
        .mono (0.035f, true, true)
        .tape (0.03f, 0.03f, 0.35f, 0.0f, 0.25f)
        .chorus (0.15f, 0.35f, 0.3f)
        .delay (EighthD, 0.25f, 0.08f)
        .reverb (0.05f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .wheelVibrato (16.0f, 5.6f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SHINE").mod (M::Macro2, level (B), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "pop", "bright", "clean", "mono", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Bass: speak within 10 ms, stop within 0.8 s; no reverb, mono low end
    // =========================================================================================
    b.add ("Bass", "Elastic Bass", "A springy, elastic bass for bubblegum bass and hyperpop: a sine and a bouncy, hollow wave whose pitch dips on every note and springs back past it before it settles, warmed by a tube. Play short, bouncing bass lines; every note springs, even fast ones. M1 tone, M2 spring, M3 length, M4 sub; hard notes are brighter and the mod wheel opens the filter.")
        .wave (A, "Sine", 0.0f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Donk", 0.6f, 0.45f).phase (B, 0.0f, 0.0f)
        .wave (C, "Sine", 0.0f, 0.35f).tune (C, 1).phase (C, 0.0f, 0.0f)
        .lfoHz (1, springDip(), 6.0f, LfoMode::OneShot)
        .mod (M::Lfo2, pitch (A), st (4.0f)).mod (M::Lfo2, pitch (B), st (4.0f)).mod (M::Lfo2, pitch (C), st (4.0f))
        .filter (0, FT::LP24, 900.0f, 0.15f, 0.0f, 0.4f)
        .env (2, 0.0f, 0.25f, 0.2f, 0.1f).mod (M::Env3, cut (0), oct (1.5f))
        .env (0, 0.001f, 0.8f, 0.5f, 0.12f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.5f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .stereo (1.0f, 150.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (1.2f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SPRING").mod (M::Macro2, lfoRate (1), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f).mod (M::Macro3, envP (0, EnvP::Release), 0.08f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.15f).mod (M::Macro4, level (B), -0.1f)
        .tags ({ "pop", "hip-hop", "punchy", "sub", "mono", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Crunch Sub", "A crunchy kick-bass for hyperpop and rage-leaning trap: a sine that knocks down from an octave up, with an octave-up crunch from Sine Fold riding on it while the sub underneath stays round and mono. Play it on the kick pattern, following the roots; overlap notes to slide between them over about an eighth of a second. M1 tone, M2 crunch, M3 length, M4 knock; hard notes crunch harder and the mod wheel opens it.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.045f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .filter (0, FT::LP24, 2200.0f, 0.1f, 0.0f, 0.3f)
        .env (2, 0.0f, 0.3f, 0.3f, 0.1f).mod (M::Env3, cut (0), oct (1.0f))
        .env (0, 0.0005f, 0.6f, 0.4f, 0.12f).envShape (0, 0.0f, -0.3f, -0.3f)
        .mono (0.13f, true, true)
        .dist (DistType::SineFold, 0.55f, 0.6f, 0.8f)
        .transient (0.2f, -0.1f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .stereo (1.0f, 150.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "CRUNCH").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pid::DistMix, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Release), 0.08f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.04f).mod (M::Macro4, pid::TransAttack, 0.2f)
        .tags ({ "pop", "trap", "punchy", "sub", "dirty", "glide", "mono", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Squishy Bass", "A squishy, vocal bass for bubblegum bass and hyperpop: the Gloss Saw through a Formant filter that squishes from oo to ah on every note and keeps squishing in quarter notes, over a sine that goes straight out, so the low end stays whole. Play bouncy lines and let notes overlap to slide; hard notes squish wider. M1 tone, M2 squish, M3 length, M4 sub; the mod wheel opens the vowel.")
        .wave (A, "Gloss Saw", 0.4f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.75f).direct (B).phase (B, 0.0f, 0.0f)
        .filter (0, FT::Formant, 600.0f, 0.3f).morph (0, 0.85f)
        .env (1, 0.01f, 0.2f, 0.15f, 0.1f).mod (M::Env2, morphOf (0), -0.5f)
        .lfo (1, LfoShape::triangle(), Quarter, LfoMode::Trigger).mod (M::Lfo2, morphOf (0), 0.2f)
        .filter (1, FT::LP24, 2400.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.001f, 0.7f, 0.5f, 0.12f)
        .mono (0.06f, true, true)
        .dist (DistType::Tube, 0.25f, 0.45f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .stereo (1.0f, 150.0f)
        .mod (M::Velocity, morphOf (0), -0.15f)
        .mod (M::ModWheel, morphOf (0), -0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.5f))
        .macro (1, "SQUISH").mod (M::Macro2, envP (1, EnvP::Decay), 0.1f).mod (M::Macro2, reso (0), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f).mod (M::Macro3, envP (0, EnvP::Release), 0.08f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.12f).mod (M::Macro4, level (A), -0.1f)
        .tags ({ "pop", "hip-hop", "punchy", "deep", "glide", "mono", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Chords: speak within 20 ms, stop within 1.5 s; full, with a root underneath
    // =========================================================================================
    b.add ("Chords", "Glossy Chords", "Maximal, glossy chords for hyperpop and maximal pop: the Gloss Saw in two voices, the Gloss Saw again an octave up, a triangle on the note and a soft triangle an octave below for the root, squeezed bright and dense by the Multiband effect. Play wide, held voicings; they speak at once and stop a third of a second after you let go. M1 tone, M2 gloss, M3 length, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Gloss Saw", 0.3f, 0.42f).unison (A, 2, 0.08f, 0.6f, 0.4f)
        .wave (B, "Gloss Saw", 0.6f, 0.15f).tune (B, 1)
        .wave (C, "Triangle", 0.0f, 0.3f).phase (C, 0.0f, 0.0f)
        .sub (SubShape::Triangle, -1, 0.18f)
        .filter (0, FT::LP24, 1700.0f, 0.1f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.7f, 0.3f, 0.3f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.002f, 1.5f, 0.6f, 0.32f)
        .voices (8)
        .multiband (0.45f, 0.0f, 0.4f, -4.0f, 1.0f, -3.0f)
        .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.25f)
        .chorus (0.1f, 0.3f, 0.3f)
        .eq (0.0f, -2.0f, -1.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (0.75f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "GLOSS").mod (M::Macro2, pid::MbDepth, 0.35f).mod (M::Macro2, level (B), 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "bright", "wide", "lush", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "Sheen Chords", "Full chords with a metallic sheen on top, for hyperpop and maximal pop: the Gloss Saw in two voices over a triangle on the note and a soft root an octave below, a Gloss Saw top layer an octave up on a filter of its own, and the Shifter moving a copy of the chord up by 900 hertz, so the metal lands on top and the root stays clean. Play wide voicings and hold them; they stop a third of a second after you let go. M1 tone, M2 sheen, M3 length, M4 space; hard notes and aftertouch bring more sheen, and the mod wheel adds vibrato.")
        .wave (A, "Gloss Saw", 0.3f, 0.4f).unison (A, 2, 0.06f, 0.6f, 0.35f)
        .wave (B, "Triangle", 0.0f, 0.42f).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Triangle, -1, 0.18f)
        .wave (C, "Gloss Saw", 0.7f, 0.15f).tune (C, 1).toFilter2 (C)
        .parallel()
        .filter (0, FT::LP24, 1200.0f, 0.1f, 0.0f, 0.4f)
        .filter (1, FT::HP12, 900.0f, 0.1f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.7f, 0.3f, 0.3f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.002f, 1.5f, 0.6f, 0.32f)
        .voices (8)
        .shifter (ShiftMode::Shift, 900.0f, 0.15f, 0.0f, 0.22f)
        .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.25f)
        .chorus (0.12f, 0.3f, 0.3f)
        .eq (0.0f, -2.0f, -1.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (0.75f, 200.0f)
        .mod (M::Velocity, pid::ShiftMix, 0.1f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, pid::ShiftMix, 0.1f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (C), 0.1f)
        .macro (1, "SHEEN").mod (M::Macro2, pid::ShiftMix, 0.2f).mod (M::Macro2, pid::ShiftFb, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "metallic", "lush", "wide", "unison", "parallel-filter", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Vocal: speak within 60 ms, stop within 1.5 s, hold while the key is down
    // =========================================================================================
    b.add ("Vocal", "Helium Voice", "A pitched-up, helium voice for nightcore and hyperpop hooks: the Aah voices with their formants moved up by the Vowel effect and an octave-up double from the Pitch effect, over a sine on the note that keeps it full. Hold chords or single notes high on the keyboard; it speaks at once and stops a third of a second after you let go. M1 tone, M2 helium, M3 length, M4 space; hard notes are brighter and aftertouch opens the vowel.")
        .sample (A, "Choir Aah", 0.65f)
        .wave (B, "Sine", 0.0f, 0.5f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP12, 6000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.008f, 0.5f, 0.85f, 0.3f)
        .voices (8)
        .vowel (0.0f, 0.5f, 7.0f, 0.3f, 0.15f, 0.0f, 0.7f)
        .pitchFx (12, 0.25f, 0.0f, 0.55f, 50.0f)
        .tape (0.03f, 0.03f, 0.3f, 0.0f, 0.2f)
        .chorus (0.2f, 0.35f, 0.3f)
        .reverb (0.08f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, pid::VowelVowel, 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "HELIUM").mod (M::Macro2, pid::VowelShift, 0.12f).mod (M::Macro2, pid::PitchMix, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Attack), 0.03f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "airy", "bright", "sample", "wavetable", "velocity", "aftertouch" });

    b.add ("Vocal", "Doll Voice", "A tiny, robotic ah for hyperpop and digicore: the Vowels table stepped into a digital grain by Quantize warp, shaped into a small, high ah by the Vowel effect, over a sine an octave below that keeps it round. Hold notes or chords; played hard it steps coarser, and aftertouch opens the vowel. M1 tone, M2 robot, M3 length, M4 space.")
        .wave (A, "Vowels", 0.0f, 0.5f).warp (A, WarpMode::Quantize, 0.35f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.3f)
        .lfo (1, LfoShape::triangle(), Bar1, LfoMode::Trigger).mod (M::Lfo2, pos (A), 0.15f)
        .env (0, 0.008f, 0.4f, 0.85f, 0.3f)
        .voices (8)
        .vowel (0.0f, 0.6f, 5.0f, 0.5f, 0.0f, 0.0f, 0.75f)
        .tape (0.03f, 0.03f, 0.35f, 0.0f, 0.2f)
        .chorus (0.15f, 0.35f, 0.3f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, warpOf (A), 0.2f)
        .mod (M::Aftertouch, pid::VowelVowel, 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "ROBOT").mod (M::Macro2, warpOf (A), 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Attack), 0.03f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "digital", "glitchy", "warp", "wavetable", "velocity", "aftertouch" });

    // =========================================================================================
    // FX: one long note
    // =========================================================================================
    b.add ("FX", "Confetti Burst", "A glittery burst for hyperpop drops and transitions: a bright FM sparkle that jumps to a new random pitch many times a second as it fades, a shimmer over it, a noise spray, and a low pop that gives it weight. Play one note at the top of a drop or at the end of a phrase; it sparkles for about a second. M1 tone, M2 glitter, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.55f).tune (A, 2).phase (A, 0.0f, 0.0f)
        .wave (B, "Shimmer", 0.8f, 0.36f).tune (B, 1)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.08f)
        .wave (C, "Sine", 0.0f, 0.65f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .lfoHz (1, LfoShape::sine(), 18.0f, LfoMode::Free).lfoRandom (1, false)
        .mod (M::Lfo2, pitch (A), st (12.0f))
        .env (1, 0.0f, 0.06f, 0.0f, 0.03f).mod (M::Env2, pitch (C), st (12.0f))
        .noise (NoiseType::White, 0.0f, 0.2f)
        .env (2, 0.0f, 0.25f, 0.0f, 0.15f).mod (M::Env3, pid::NoiseLevel, 0.3f)
        .filter (0, FT::LP24, 8000.0f, 0.1f)
        .env (0, 0.001f, 1.2f, 0.0f, 0.4f).envShape (0, 0.0f, -0.3f, -0.3f)
        .voices (8)
        .delay (Sixteenth, 0.3f, 0.15f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .reverb (0.1f, 1.5f, 0.6f, 0.6f).reverbTone (300.0f, 8000.0f, 30.0f)
        .stereo (1.2f, 200.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, pos (B), -0.3f)
        .macro (1, "GLITTER").mod (M::Macro2, lfoRate (1), 0.08f).mod (M::Macro2, xmodOf (A), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.14f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "pop", "experimental", "bright", "glitchy", "fm", "wavetable" });

    b.add ("FX", "Glitch Flip", "A glitchy reverse flip for hyperpop and glitchcore transitions: a Gloss Saw and a sine swell in backwards as the filter opens, then flip up a fifth and break into stuttering repeats that drop in pitch, holding while the key is down. Play one note just before a drop; the flip lands a little under half a second after the key. M1 tone, M2 glitch, M3 length, M4 space.")
        .wave (A, "Gloss Saw", 0.5f, 0.6f).unison (A, 3, 0.1f, 0.6f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP24, 400.0f, 0.2f, 0.0f, 0.3f)
        .env (1, 0.4f, 0.1f, 0.5f, 0.2f).envShape (1, 0.6f, 0.0f, 0.0f).mod (M::Env2, cut (0), oct (3.5f))
        .env (2, 0.4f, 0.02f, 1.0f, 0.1f).envShape (2, 0.9f, 0.0f, 0.0f).mod (M::Env3, pitch (A), st (7.0f)).mod (M::Env3, pitch (B), st (7.0f))
        .env (0, 0.42f, 0.3f, 0.55f, 0.2f).envShape (0, 0.6f, -0.2f, -0.3f)
        .voices (8)
        .stutter (ThirtySecond, 0.6f, 6, 0.3f, 0.4f, 1.0f)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .reverb (0.08f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "GLITCH").mod (M::Macro2, pid::StutChance, 0.3f).mod (M::Macro2, pid::StutPitch, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.18f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "experimental", "glitchy", "unison", "wavetable" });

    b.add ("FX", "Zip Up", "A zipper-like rise for hyperpop and pop build-ups: the Gloss Saw climbing two octaves over a second and a half, chopped into zipper teeth by amplitude modulation that speeds up as it rises, with a sine climbing under it. Play one note and hold it into the drop; let go to stop it. M1 tone, M2 teeth, M3 length, M4 space.")
        .wave (A, "Gloss Saw", 0.5f, 0.62f).tune (A, -2)
        .wave (B, "Square", 0.0f, 0.0f).tune (B, -4)
        .xmod (A, XmodMode::AM, XmodSrc::OscB, 0.7f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -3).phase (C, 0.0f, 0.0f)
        .env (1, 1.5f, 0.0f, 1.0f, 0.15f).envShape (1, 0.4f, 0.0f, 0.0f)
        .mod (M::Env2, pitch (A), st (24.0f)).mod (M::Env2, pitch (B), st (24.0f)).mod (M::Env2, pitch (C), st (24.0f))
        .filter (0, FT::LP24, 900.0f, 0.2f, 0.0f, 0.3f)
        .mod (M::Env2, cut (0), oct (2.5f))
        .env (0, 0.005f, 0.0f, 1.0f, 0.15f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "TEETH").mod (M::Macro2, xmodOf (A), 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (1, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "pop", "electro", "rhythmic", "bright", "wavetable" });
}

} // namespace cnoidal::bank
