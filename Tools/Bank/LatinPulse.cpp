// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Latin Pulse": the synth roles of reggaeton and dembow, Latin trap, digital
// dancehall, moombahton, cumbia digital, guaracha and soca (pack 14 of docs/presets-500-plan.md).
// Nothing in the shipped bank is tagged or described for these scenes: it has no digital square
// riddim bass, no squealing pluck and no 3+3+2 patterns. Like every sound made after the plan, each
// one here is held to the solid, polished and novelty checks as well as the style guide.
//
// The owner's priority for the 500 holds throughout: not small, weak or brittle, and not washed out.
// Every sound has a body layer (a sine or triangle at the root or an octave down) under what gives
// it its character, saturation from Tube, Tape or Soft Clip for density, the slow drift of the
// polish recipe, a mono low end, QUALITY 2x, and little or no reverb: M4 brings the space on the
// melodic sounds and the sub or the knock on the basses. The basses and the kick-bass hit with a
// real sub and a firm attack, because the dembow and dancehall low end is the point of the pack.
// Macros follow R8: M1 tone, M2 character, M3 time, M4 space (on basses, SUB or KNOCK).
//
// The pack leans on four parts of the engine: the Tremolo (a 1/32 flutter, a slow auto-pan, an
// accelerating roll), comb filters that squeal, aftertouch to pitch, and S1 patterns in 3+3+2 and
// 3-2. Sequences play rhythm on the held notes, never a tune.
//
// The brief, one line per sound (role, then behaviour):
//   Bass      Digital Square Bass (a hollow pulse that narrows as it strikes, short, over a sine an
//             octave down: the one-key riddim bass), Pocket Boom (the Kick sample's click over a sine
//             that drops nine semitones into the note, with a triangle thump an octave up, driven
//             through a tube), Rubbery Drop (a saw and a square diving seven semitones into each
//             note through a resonant ladder, over a steady sub), Scoop Bass (a round triangle and
//             sine scooping up two semitones into each note), Bending Sub (a sine with a clipped
//             octave that fades, whose pitch dips two semitones under aftertouch; MPE, so each
//             note bends under its own pressure)
//   Pluck     Sunny Pluck (bright saws with a pitch flick and one dotted-eighth echo, over a
//             triangle an octave down), Squeak Pluck (two sines whose ratio slides from 2.4 to 2,
//             through a comb that squeals into place, with a wobble that fades), Nasal Pluck (a
//             narrow pulse through a formant at "e", over a triangle), Ringing Drop (FM at three and a
//             half that rings and fades, dropping an octave into the note over a sine)
//   Lead      Carnival Lead (three detuned squares over a sine, fast vibrato on the wheel), Flutter
//             Lead (saws fluttering through a 1/32 Tremolo), Soft Square Lead (a square with few
//             harmonics, chorus and a slow vibrato that fades in), Talking Square (a pulse through a
//             formant that the mod wheel moves from "a" to "u")
//   Drums     Tight Rim (the Rim sample, tuned up, tightened, with a short woody tone), Crisp Clap
//             (the Clap sample with a short bright noise tail), Metal Shell (the Tom High sample ring-
//             modulated into a metallic shell hit), Scraper (noise through two bands, gated fast)
//   Sequence  Tresillo Pulse (a held note gated 3+3+2 by S1), Cross Rhythm (chords gated in the 3-2
//             pattern by S1, the filter in dotted quarters against it), Shuffle Ticks (swung
//             sixteenth ticks on the held chord, S1 setting the accents)
//   FX        Party Riser (noise and saws rising through a Tremolo that speeds up), Whoosh Stop (a
//             whoosh cut into falling repeats by the Stutter, then silence)
//   Pad       Sultry Pad (warm saws auto-panning slowly through the Tremolo), Night Plaza (a dark
//             square pad, the filter on the wheel, the Grains effect behind it)
//   Chords    Romance Chords (soft saw chords over a triangle at the root and a quiet sine a
//             twelfth up, with an echo on the swung eighth) ⚑
//
// Squeak Pluck stands in for the Rubber table that Club Rap & Footwork builds: two sines do what
// the table will (a ratio sliding from 1:2.4 to 1:2), and it moves to the table when the packs meet.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addLatinPulse (Bank& b)
{
    b.pack ("Latin Pulse");

    // =========================================================================================
    // Bass: speak within 10 ms, stop within 0.8 s, mono low end, no reverb
    // =========================================================================================
    b.add ("Bass", "Digital Square Bass", "A hollow digital square bass with a short decay, the one-key riddim bass of digital dancehall: a pulse that starts narrow and opens to a square as it strikes, over a sine an octave down. Play the riddim on one key or follow the roots; each note is short and hits the same way. M1 tone, M2 pulse, M3 length, M4 sub; hard notes open brighter, and the mod wheel narrows the pulse.")
        .wave (A, "Pulse Width", 0.0f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.7f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 850.0f, 0.22f, 0.1f, 0.5f)
        .env (1, 0.0f, 0.16f, 0.15f, 0.08f).mod (M::Env2, cut (0), oct (2.2f))
        .env (2, 0.0f, 0.12f, 0.0f, 0.06f).mod (M::Env3, pos (A), 0.4f)
        .env (0, 0.001f, 0.45f, 0.35f, 0.1f).envShape (0, 0.0f, -0.3f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.4f, 0.6f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .mod (M::Velocity, cut (0), oct (1.2f))
        .mod (M::ModWheel, pos (A), 0.4f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "PULSE").mod (M::Macro2, pos (A), 0.45f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.08f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.3f)
        .tags ({ "latin", "digital", "hollow", "punchy", "short", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Pocket Boom", "A short, tuned kick-bass for the 3+3+2 dembow pattern: the Kick sample's click over a sine that drops nine semitones into the note, with a triangle thump an octave up and a tube for weight. Play the pattern on the root, one note at a time; a new hit cuts the last. M1 tone, M2 drive, M3 length, M4 knock; hard notes knock and drive harder, and the mod wheel lengthens it.")
        .sample (A, "Kick", 0.5f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.9f).phase (B, 0.0f, 0.0f)
        .wave (C, "Triangle", 0.0f, 0.0f).tune (C, 1).phase (C, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.045f, 0.0f, 0.03f).envShape (1, 0.0f, -0.4f, 0.0f).mod (M::Env2, pitch (B), st (9.0f)).mod (M::Env2, pitch (C), st (9.0f))
        .env (2, 0.0005f, 0.14f, 0.0f, 0.05f).mod (M::Env3, level (C), 0.45f)
        .filter (0, FT::LP24, 3500.0f, 0.05f)
        .env (0, 0.0005f, 0.5f, 0.0f, 0.12f).envShape (0, 0.0f, -0.25f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.45f, 0.6f)
        .transient (0.3f, 0.0f, 0.5f)
        .mod (M::Velocity, level (A), 0.3f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "KNOCK").mod (M::Macro4, level (A), 0.3f)
        .tags ({ "latin", "hip-hop", "punchy", "sub", "short", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Rubbery Drop", "A fat, rubbery bass for moombahton that dives into every note: a saw and a square drop seven semitones through a resonant ladder filter while a sine sub holds the floor. Play short, bouncing lines; every note dives afresh, and the low end stays mono. M1 tone, M2 dive, M3 length, M4 sub; hard notes open wider, aftertouch adds resonance, and the mod wheel lengthens the dive.")
        .wave (A, "Analog Saw", 0.0f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Analog Square", 0.0f, 0.45f).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.45f, true)
        .filter (0, FT::LadderLP24, 420.0f, 0.45f, 0.15f, 0.4f).gain (0, 4.0f)
        .env (1, 0.0f, 0.2f, 0.2f, 0.1f).mod (M::Env2, cut (0), oct (2.5f))
        .env (2, 0.0005f, 0.12f, 0.0f, 0.05f).envShape (2, 0.0f, 0.3f, 0.0f).mod (M::Env3, pitch (A), st (7.0f)).mod (M::Env3, pitch (B), st (7.0f))
        .env (0, 0.001f, 0.6f, 0.55f, 0.12f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .chorus (0.2f, 0.5f, 0.3f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, reso (0), 0.25f)
        .mod (M::ModWheel, envP (2, EnvP::Decay), 0.15f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DIVE").mod (M::Macro2, envP (2, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.12f)
        .tags ({ "latin", "punchy", "analog", "short", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Scoop Bass", "A round bass that scoops up two semitones into each note, the cumbia bass role: a triangle and a sine a fifth and an octave apart in their harmonics, through a soft low-pass, with a sub an octave down. Play roots and fifths on the beat; every note slides up into place. M1 tone, M2 scoop, M3 length, M4 sub; hard notes are brighter, and the mod wheel opens it.")
        .wave (A, "Triangle", 0.0f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.25f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.35f, true)
        .filter (0, FT::LP12, 700.0f, 0.15f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.2f, 0.2f, 0.1f).mod (M::Env2, cut (0), oct (1.5f))
        .env (2, 0.0f, 0.07f, 0.0f, 0.05f).envShape (2, 0.0f, 0.3f, 0.0f).mod (M::Env3, pitch (A), -st (2.0f)).mod (M::Env3, pitch (B), -st (2.0f))
        .env (0, 0.001f, 0.7f, 0.5f, 0.12f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.02f, 0.0f, 0.35f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SCOOP").mod (M::Macro2, envP (2, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.35f)
        .tags ({ "latin", "warm", "smooth", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Bending Sub", "A deep sub for Latin trap whose pitch dips two semitones under aftertouch: a sine with a clipped octave above it that is bright at the strike and fades, warmed by a tube. Press into a held note to bend it down and ease off to bring it back (on an MPE controller each note bends under its own pressure, and sliding up the key opens it); overlap notes for a short slide. M1 tone, M2 drive, M3 length, M4 sub; hard notes are brighter, and the mod wheel adds drive.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Clipped Sine", 0.2f, 0.3f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.35f, true)
        .filter (0, FT::LP24, 1100.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.0f, 0.45f, 0.35f, 0.2f).mod (M::Env2, pos (B), 0.5f).mod (M::Env2, level (B), 0.2f)
        .env (0, 0.002f, 1.2f, 0.75f, 0.18f)
        .mono (0.05f, true, true)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, cut (0), oct (1.0f))
        .dist (DistType::Tube, 0.35f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .mod (M::Aftertouch, pitch (A), -st (2.0f))
        .mod (M::Aftertouch, pitch (B), -st (2.0f))
        .mod (M::Velocity, level (B), 0.2f)
        .mod (M::ModWheel, pid::DistDrive, 0.3f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f).mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.35f)
        .tags ({ "latin", "trap", "sub", "deep", "smooth", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel", "mpe", "mono" });

    // =========================================================================================
    // Pluck: speak within 10 ms, stop within 1.2 s
    // =========================================================================================
    b.add ("Pluck", "Sunny Pluck", "A bright, short pluck for reggaeton with a pitch flick at the front and one dotted-eighth echo: detuned saws snap open over a triangle an octave down. Play chords or off-beat stabs; the echo answers each one once and is gone. M1 tone, M2 flick, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Saw Build", 0.75f, 0.45f).unison (A, 3, 0.1f, 0.6f, 0.8f)
        .wave (B, "Triangle", 0.0f, 0.7f).tune (B, -1)
        .filter (0, FT::LP24, 1400.0f, 0.2f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.22f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (2.5f))
        .env (2, 0.0f, 0.025f, 0.0f, 0.02f).mod (M::Env3, pitch (A), st (5.0f)).mod (M::Env3, pitch (B), st (5.0f))
        .env (0, 0.001f, 0.5f, 0.0f, 0.2f)
        .voices (8)
        .tape (0.02f, 0.01f, 0.25f, 0.0f, 0.15f)
        .chorus (0.2f, 0.4f, 0.3f)
        .delay (EighthD, 0.0f, 0.15f, DelayMode::PingPong).delayTone (250.0f, 5000.0f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .comp (-18.0f, 3.0f, 3.0f, 4.0f, 80.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.2f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FLICK").mod (M::Macro2, envP (2, EnvP::Decay), 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f).mod (M::Macro3, envP (1, EnvP::Decay), 0.05f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayFb, 0.3f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "latin", "pop", "bright", "plucky", "short", "unison", "wavetable", "velocity" });

    b.add ("Pluck", "Squeak Pluck", "A rubbery, squeaky pluck for moombahton: two sines whose ratio slides from 2.4 down to an octave, through a comb filter that squeals as it slides into place, with a pitch wobble that fades. Play short, bouncy riffs; each note squeaks afresh over a soft triangle an octave down. M1 tone, M2 squeak, M3 length, M4 space; hard notes squeal harder.")
        .wave (A, "Sine", 0.0f, 0.55f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (2, 0.0f, 0.15f, 0.0f, 0.1f).mod (M::Env3, pitch (B), st (3.2f))
        .wave (C, "Triangle", 0.0f, 0.4f).tune (C, -1)
        .filter (0, FT::LP24, 4500.0f, 0.1f, 0.0f, 0.3f)
        .filter (1, FT::CombPlus, 523.0f, 0.7f, 0.0f, 1.0f)
        .f (1, FltP::Mix, 0.6f)
        .env (1, 0.0f, 0.09f, 0.0f, 0.05f).mod (M::Env2, cut (1), oct (0.6f))
        .lfoHz (0, LfoShape::sine(), 9.0f, LfoMode::Trigger)
        .env (3, 0.0f, 0.35f, 0.0f, 0.1f)
        .mod (M::Lfo1, pitch (A), st (0.5f), M::Env4).mod (M::Lfo1, pitch (B), st (0.5f), M::Env4)
        .env (0, 0.001f, 0.45f, 0.0f, 0.18f)
        .voices (8)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.15f)
        .chorus (0.15f, 0.5f, 0.3f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .comp (-18.0f, 3.0f, 3.0f, 4.0f, 80.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, reso (1), 0.15f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SQUEAK").mod (M::Macro2, reso (1), 0.12f).mod (M::Macro2, filterParam (1, FltP::Level), 0.08f).mod (M::Macro2, envP (1, EnvP::Decay), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "bright", "plucky", "short", "wavetable", "velocity" });

    b.add ("Pluck", "Nasal Pluck", "A nasal, reedy pluck for cumbia-digital riffs: a narrow pulse through a formant filter held near an \"e\", over a soft triangle an octave down, opening a little on every note. Play quick riffs and off-beat figures in the middle of the keyboard. M1 tone, M2 vowel, M3 length, M4 space; hard notes open the vowel.")
        .wave (A, "Pulse Width", 0.45f, 0.55f)
        .wave (B, "Triangle", 0.0f, 0.45f).tune (B, -1)
        .filter (0, FT::LP24, 3200.0f, 0.1f, 0.0f, 0.4f)
        .filter (1, FT::Formant, 1000.0f, 0.5f, 0.0f, 0.0f).morph (1, 0.3f)
        .env (1, 0.0f, 0.18f, 0.0f, 0.1f).mod (M::Env2, morphOf (1), -0.12f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.55f, 0.0f, 0.2f)
        .voices (8)
        .dist (DistType::Tube, 0.25f, 0.4f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .chorus (0.15f, 0.6f, 0.25f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (1), -0.1f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "VOWEL").mod (M::Macro2, morphOf (1), 0.18f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "hollow", "plucky", "short", "wavetable", "velocity" });

    b.add ("Pluck", "Ringing Drop", "A round, metallic drop for soca's bright riffs: a sine struck by a partial three and a half times its pitch that rings and fades, dropping an octave into the note, over a pure sine body. Play bright, busy riffs high on the keyboard; each note rings briefly and settles round. M1 tone, M2 ring, M3 length, M4 space; hard notes ring brighter.")
        .wave (A, "Sine", 0.0f, 0.7f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 10, -31.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.1f)
        .env (1, 0.0f, 0.8f, 0.0f, 0.2f).mod (M::Env2, xmodOf (A), 0.3f)
        .env (2, 0.0f, 0.03f, 0.0f, 0.02f).mod (M::Env3, pitch (A), st (12.0f)).mod (M::Env3, pitch (B), st (12.0f))
        .wave (C, "Triangle", 0.0f, 0.45f).tune (C, -1)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.001f, 0.6f, 0.0f, 0.22f)
        .voices (8)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.15f)
        .chorus (0.15f, 0.4f, 0.3f)
        .reverb (0.07f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.12f)
        .macro (1, "RING").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "metallic", "bright", "plucky", "fm", "wavetable", "velocity" });

    // =========================================================================================
    // Lead: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Lead", "Carnival Lead", "A bright, detuned square lead for soca's carnival riffs: three squares a few cents apart over a sine an octave down, with a tube edge. Play quick, punchy riffs; push the mod wheel for a fast, wide vibrato. M1 tone, M2 width, M3 length, M4 space; hard notes and aftertouch are brighter.")
        .wave (A, "Square", 0.0f, 0.45f).unison (A, 3, 0.12f, 0.65f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 1800.0f, 0.15f, 0.0f, 0.2f)
        .env (1, 0.0f, 0.3f, 0.5f, 0.2f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.002f, 0.8f, 0.8f, 0.18f)
        .mono (0.02f, true, true)
        .dist (DistType::Tube, 0.25f, 0.4f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.15f)
        .chorus (0.18f, 0.5f, 0.3f)
        .delay (EighthD, 0.2f, 0.1f, DelayMode::PingPong).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.7f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (45.0f, 7.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WIDTH").mod (M::Macro2, detuneOf (A), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "latin", "bright", "detuned", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel", "mono" });

    b.add ("Lead", "Flutter Lead", "A lead that flutters through a Tremolo at a thirty-second note, for guaracha: two saws over a triangle an octave down, chopped into a fast, even shimmer locked to the tempo. Play held notes and short riffs and let the flutter carry them; the mod wheel deepens it. M1 tone, M2 flutter, M3 length, M4 space; hard notes are brighter and aftertouch adds vibrato.")
        .wave (A, "Analog Saw", 0.0f, 0.55f).unison (A, 2, 0.08f, 0.6f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 2600.0f, 0.15f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.3f, 0.5f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.002f, 0.8f, 0.85f, 0.18f)
        .mono (0.02f, true, true)
        .tremolo (ThirtySecond, 0.55f, 0.3f, 0.0f)
        .dist (DistType::SoftClip, 0.2f, 0.4f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.15f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::TremDepth, 0.35f)
        .lfoHz (2, LfoShape::sine(), 5.5f, LfoMode::Trigger)
        .mod (M::Lfo3, fine (A), ct (25.0f), M::Aftertouch).mod (M::Lfo3, fine (B), ct (25.0f), M::Aftertouch)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FLUTTER").mod (M::Macro2, pid::TremDepth, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "rhythmic", "bright", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel", "mono" });

    b.add ("Lead", "Soft Square Lead", "A soft square lead with chorus and a slow vibrato that fades in, for the cumbia-digital top line: a square with few harmonics over a sine an octave down, gliding a little between overlapping notes. Play singing lines and hold the long notes for the vibrato; the mod wheel deepens it. M1 tone, M2 edge, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Square Build", 0.42f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1)
        .filter (0, FT::LP12, 1800.0f, 0.1f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.4f, 0.6f, 0.2f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.003f, 0.8f, 0.85f, 0.2f)
        .mono (0.065f, true, true)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.2f)
        .chorus (0.3f, 0.45f, 0.4f)
        .delay (Quarter, 0.2f, 0.08f, DelayMode::PingPong).delayTone (300.0f, 4500.0f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .autoVibrato (14.0f, 4.6f, 0.3f, 0.5f)
        .wheelVibrato (28.0f, 4.6f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "EDGE").mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "latin", "soft", "smooth", "warm", "glide", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Talking Square", "A square lead that talks: a pulse through a formant filter whose vowel follows the mod wheel from \"a\" through \"i\" to \"u\", over a sine an octave down. Play a line and ride the wheel to make it speak; every note opens the mouth a little. M1 tone, M2 vowel, M3 length, M4 space; hard notes open wider and aftertouch adds vibrato.")
        .wave (A, "Pulse Width", 0.15f, 0.55f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1)
        .filter (0, FT::LP24, 4000.0f, 0.1f, 0.0f, 0.3f)
        .filter (1, FT::Formant, 1000.0f, 0.55f, 0.0f, 0.0f).morph (1, 0.05f).gain (1, 6.0f)
        .env (1, 0.0f, 0.25f, 0.0f, 0.15f).mod (M::Env2, morphOf (1), 0.1f)
        .env (0, 0.0005f, 0.8f, 0.85f, 0.18f)
        .mono (0.03f, true, true)
        .dist (DistType::Tube, 0.25f, 0.4f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.15f)
        .chorus (0.15f, 0.5f, 0.3f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::ModWheel, morphOf (1), 0.9f)
        .mod (M::Velocity, cut (1), oct (0.3f))
        .lfoHz (2, LfoShape::sine(), 5.5f, LfoMode::Trigger)
        .mod (M::Lfo3, fine (A), ct (25.0f), M::Aftertouch).mod (M::Lfo3, fine (B), ct (25.0f), M::Aftertouch)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "VOWEL").mod (M::Macro2, morphOf (1), 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "hollow", "wavetable", "velocity", "aftertouch", "mod-wheel", "mono" });

    // =========================================================================================
    // Drums: no solid limits; a real body under every hit
    // =========================================================================================
    b.add ("Drums", "Tight Rim", "A tight, bright rim shot for the 3+3+2 pattern: the Rim sample tuned a little higher and shortened, with a short woody tone under the click and a tube for body. Every key plays the same drum; play the pattern on one key. M1 tone, M2 wood, M3 length, M4 room; hard hits are brighter and knock harder.")
        .sample (A, "Rim", 1.0f).fixedPitch (A).tune (A, 0, 3)
        .wave (B, "Triangle", 0.0f, 0.0f).fixedPitch (B).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .env (2, 0.0005f, 0.05f, 0.0f, 0.03f).mod (M::Env3, level (B), 0.45f)
        .filter (0, FT::HP12, 350.0f, 0.05f)
        .filter (1, FT::Peak, 1700.0f, 0.45f, 0.0f, 0.0f)
        .env (0, 0.0005f, 0.12f, 0.0f, 0.05f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .transient (0.1f, -0.2f, 0.5f)
        .fxFilter (FT::LP12, 7500.0f, 0.05f)
        .comp (-18.0f, 3.0f, 3.0f, 3.0f, 60.0f)
        .reverb (0.0f, 0.6f, 0.2f).reverbTone (300.0f, 7000.0f, 20.0f)
        .mod (M::Velocity, pid::FxfCutoff, oct (1.0f))
        .mod (M::Velocity, level (B), 0.2f)
        .macro (0, "TONE").mod (M::Macro1, pid::FxfCutoff, oct (1.0f))
        .macro (1, "WOOD").mod (M::Macro2, level (B), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.07f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbSize, 0.15f)
        .tags ({ "latin", "percussive", "short", "bright", "dry", "sample", "velocity", "mono" });

    b.add ("Drums", "Crisp Clap", "A crisp clap with a short, bright noise tail: the Clap sample, punched up and warmed, with a burst of hiss that carries the snap and is gone in a fifth of a second. Every key plays the same drum; put it on the backbeat or the 3+3+2 accents. M1 tone, M2 tail, M3 length, M4 room; hard hits are brighter and hiss more.")
        .sample (A, "Clap", 1.0f).fixedPitch (A)
        .noise (NoiseType::White, 0.0f, 0.3f)
        .env (1, 0.0005f, 0.18f, 0.0f, 0.08f).mod (M::Env2, pid::NoiseLevel, 0.4f)
        .filter (0, FT::HP12, 180.0f, 0.05f)
        .filter (1, FT::LP12, 9000.0f, 0.05f).gain (1, 3.0f)
        .env (0, 0.0005f, 0.35f, 0.0f, 0.12f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .transient (0.1f, 0.0f, 0.5f)
        .comp (-18.0f, 3.0f, 3.0f, 3.0f, 60.0f)
        .reverb (0.06f, 0.7f, 0.3f).reverbTone (300.0f, 8000.0f, 20.0f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .mod (M::Velocity, pid::NoiseLevel, 0.15f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "TAIL").mod (M::Macro2, envP (1, EnvP::Decay), 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.06f).mod (M::Macro4, pid::ReverbSize, 0.1f)
        .tags ({ "latin", "percussive", "bright", "punchy", "dry", "sample", "velocity", "mono" });

    b.add ("Drums", "Metal Shell", "A metallic shell hit for soca and guaracha percussion: the Tom High sample ring-modulated by a sine a twelfth above the key, so the shell clangs like struck metal over its own body. Every key plays the same shell and sets the pitch of its ring; play quick cross-rhythms and fills. M1 tone, M2 metal, M3 length, M4 room; hard hits are brighter and the mod wheel rings longer.")
        .sample (A, "Tom High", 1.0f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::RM, XmodSrc::OscB, 0.45f)
        .env (1, 0.0f, 0.2f, 0.3f, 0.1f).mod (M::Env2, xmodOf (A), 0.2f)
        .filter (0, FT::HP12, 160.0f, 0.05f)
        .filter (1, FT::LP12, 7000.0f, 0.05f, 0.0f, 0.4f).gain (1, 9.0f)
        .env (0, 0.0005f, 0.32f, 0.0f, 0.15f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::Tube, 0.35f, 0.5f)
        .reverb (0.06f, 0.8f, 0.3f).reverbTone (300.0f, 7000.0f, 20.0f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "METAL").mod (M::Macro2, xmodOf (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.05f).mod (M::Macro3, pid::AmpLevel, -0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "latin", "metallic", "percussive", "bright", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Scraper", "A scraping rasp, the scraper role of cumbia and guaracha percussion: noise through a bright band and a woody one, chopped by a fast pulse that speeds up through each stroke. Every key plays the same stroke; play long strokes on the beat and short ones between. M1 tone, M2 rasp, M3 length, M4 room; hard strokes are brighter.")
        .noise (NoiseType::Pink, 1.0f, 0.0f)
        .filter (0, FT::BP24, 2400.0f, 0.35f).gain (0, 8.0f)
        .filter (1, FT::BP12, 1000.0f, 0.3f).gain (1, 10.0f)
        .parallel()
        .lfoHz (0, LfoShape::square(), 26.0f, LfoMode::Trigger)
        .env (1, 0.0f, 0.3f, 0.0f, 0.1f).mod (M::Env2, lfoRate (0), 0.08f)
        .amp (0.85f).mod (M::Lfo1, pid::AmpLevel, 0.5f)
        .env (0, 0.002f, 0.3f, 0.0f, 0.08f).envShape (0, 0.3f, 0.2f, 0.0f)
        .mono (0.0f, false).velocity (0.6f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .fxFilter (FT::LP12, 5500.0f, 0.05f)
        .reverb (0.05f, 0.6f, 0.3f).reverbTone (300.0f, 7000.0f, 20.0f)
        .mod (M::Velocity, pid::FxfCutoff, oct (1.0f))
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f)).mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "RASP").mod (M::Macro2, lfoRate (0), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "latin", "noisy", "percussive", "rhythmic", "velocity", "mono" });

    // =========================================================================================
    // Sequence: rhythm on the held notes, no tune; speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Sequence", "Tresillo Pulse", "A held note that pulses 3+3+2, the dembow and tresillo rhythm, from S1: a warm square and saw over a sine an octave down, each hit plucked open by the filter. Hold a root or a chord; it follows the song's tempo and never plays a tune of its own. M1 tone, M2 punch, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Analog Square", 0.0f, 0.4f)
        .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, 0, 0, 6.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 700.0f, 0.2f, 0.1f, 0.4f)
        .seq (0, { 1.0f, 0.55f, 0.0f, 0.9f, 0.5f, 0.0f, 0.9f, 0.0f }, Sixteenth, SeqMode::Trigger)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .lfo (1, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger).modUni (M::Lfo2, cut (0), oct (1.8f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.15f)
        .voices (8)
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.15f)
        .chorus (0.15f, 0.5f, 0.3f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "PUNCH").mod (M::Macro2, reso (0), 0.25f).mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "rhythmic", "punchy", "warm", "sequencer", "wavetable", "velocity" });

    b.add ("Sequence", "Cross Rhythm", "Chords gated in the 3-2 cross-rhythm by S1, three hits against two across the bar, while the filter swells in dotted quarters against the pattern: soft saws over a triangle an octave down. Hold a chord; it follows the song's tempo and plays only the rhythm, never a tune. M1 tone, M2 swell, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Analog Saw", 0.0f, 0.4f).unison (A, 2, 0.07f, 0.6f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 1700.0f, 0.3f, 0.0f, 0.45f)
        .seq (0, { 1.0f, 0.6f, 0.0f, 1.0f, 0.6f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.9f, 0.55f, 0.9f, 0.55f, 0.0f, 0.0f }, Sixteenth, SeqMode::Trigger)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .lfo (1, LfoShape::triangle(), QuarterD, LfoMode::Trigger).modUni (M::Lfo2, cut (0), oct (1.2f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.15f)
        .voices (8)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.2f)
        .chorus (0.2f, 0.4f, 0.35f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SWELL").mod (M::Macro2, reso (0), 0.15f).mod (M::Macro2, driveOf (0), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "rhythmic", "warm", "sequencer", "unison", "wavetable", "velocity" });

    b.add ("Sequence", "Shuffle Ticks", "Fast, swung sixteenth ticks on the held chord for guaracha, with S1 setting the accents: each tick a short knock of a triangle with a click of noise on top. Hold a chord; the ticks follow the song's tempo and swing, and play only the rhythm. M1 tone, M2 knock, M3 length, M4 space; hard notes tick brighter.")
        .wave (A, "Triangle", 0.0f, 0.6f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .noise (NoiseType::Pink, 0.0f, 0.0f)
        .env (1, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pid::NoiseLevel, 0.35f).mod (M::Env2, pitch (A), st (5.0f))
        .filter (0, FT::LP24, 3500.0f, 0.15f, 0.0f, 0.3f)
        .env (0, 0.0005f, 0.12f, 0.0f, 0.05f)
        .arp (ArpMode::Chord, Sixteenth, 0.4f, 1, 0.3f)
        .seq (0, { 1.0f, 0.35f, 0.7f, 0.35f, 0.9f, 0.35f, 0.7f, 0.5f }, Sixteenth, SeqMode::Free).seqSwing (0, 0.3f)
        .amp (0.55f).modUni (M::Seq1, pid::AmpLevel, 0.45f)
        .voices (8)
        .dist (DistType::Tube, 0.25f, 0.4f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .reverb (0.05f, 0.8f, 0.3f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .comp (-18.0f, 3.0f, 3.0f, 3.0f, 60.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "KNOCK").mod (M::Macro2, envP (1, EnvP::Decay), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "rhythmic", "percussive", "short", "sequencer", "arp", "wavetable", "velocity" });

    // =========================================================================================
    // FX: the gesture is the point; no solid limits
    // =========================================================================================
    b.add ("FX", "Party Riser", "A bright party riser: noise and detuned saws rise over about four seconds through a Tremolo that speeds up from a slow pulse to a fast roll. Hold one note through the build and let go on the drop. M1 tone, M2 roll, M3 length, M4 space.")
        .noise (NoiseType::White, 0.8f, 0.2f)
        .wave (A, "Dual Saw", 0.3f, 0.55f).unison (A, 3, 0.15f, 0.6f, 0.9f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1)
        .env (1, 3.6f, 0.2f, 1.0f, 0.3f).envShape (1, 0.3f, 0.0f, 0.0f)
        .mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .filter (0, FT::BP12, 500.0f, 0.25f, 0.0f, 0.3f).gain (0, 8.0f)
        .mod (M::Env2, cut (0), oct (3.5f))
        .env (0, 2.5f, 0.2f, 1.0f, 0.3f).envShape (0, 0.35f, 0.0f, 0.0f)
        .voices (4)
        .tremoloHz (2.0f, 0.75f, 0.3f, 0.3f)
        .mod (M::Env2, pid::TremRate, 0.39f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .reverb (0.12f, 1.5f, 0.5f, 0.5f).reverbTone (300.0f, 8000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.6f))
        .macro (1, "ROLL").mod (M::Macro2, pid::TremRate, 0.13f).mod (M::Macro2, pid::TremDepth, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "pop", "bright", "noisy", "rhythmic", "unison", "wavetable" });

    b.add ("FX", "Whoosh Stop", "A whoosh that rushes up and is cut into a dead stop: noise and a saw swell over a second, then the Stutter repeats the last slice, falling in pitch and fading, into silence. Hold one note through the build; the stop lands on the beat. M1 tone, M2 stop, M3 length, M4 space.")
        .noise (NoiseType::Pink, 0.9f, 0.1f)
        .wave (A, "Analog Saw", 0.0f, 0.5f).unison (A, 2, 0.1f, 0.6f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .env (1, 1.0f, 0.3f, 0.0f, 0.3f).envShape (1, 0.3f, 0.0f, 0.0f)
        .mod (M::Env2, pitch (A), st (7.0f)).mod (M::Env2, pitch (B), st (7.0f))
        .filter (0, FT::BP12, 400.0f, 0.2f, 0.0f, 0.3f).gain (0, 12.0f)
        .mod (M::Env2, cut (0), oct (3.0f))
        .env (0, 0.9f, 0.55f, 0.0f, 0.2f).envShape (0, 0.35f, 0.0f, 0.0f)
        .voices (4)
        .stutter (ThirtySecond, 1.0f, 8, 0.5f, 1.0f, 0.0f)
        .e (2, EnvP::Delay, 0.95f).env (2, 0.001f, 0.1f, 1.0f, 0.1f).mod (M::Env3, pid::StutMix, 1.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.15f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (300.0f, 8000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "STOP").mod (M::Macro2, pid::StutDecay, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "noisy", "glitchy", "wavetable" });

    // =========================================================================================
    // Pad: speak within 60 ms, hold while the key is down, stop within 1.5 s
    // =========================================================================================
    b.add ("Pad", "Sultry Pad", "A warm, humid pad that auto-pans slowly from side to side through the Tremolo, for romantic reggaeton and Latin R&B: detuned saws over a triangle an octave down, softly filtered, mono at the bottom. Hold chords; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 sway, M3 time, M4 space; hard notes are brighter and the mod wheel opens it.")
        .wave (A, "Analog Saw", 0.0f, 0.35f).unison (A, 3, 0.12f, 0.6f, 0.8f)
        .wave (B, "Triangle", 0.0f, 0.6f).tune (B, -1)
        .filter (0, FT::LP24, 1300.0f, 0.45f, 0.0f, 0.4f)
        .lfo (0, LfoShape::triangle(), Bar1, LfoMode::Free).mod (M::Lfo1, cut (0), oct (0.4f))
        .env (0, 0.01f, 1.0f, 0.9f, 0.4f)
        .voices (8)
        .tremolo (Half, 0.5f, 0.0f, 1.0f)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.2f)
        .chorus (0.2f, 0.35f, 0.35f)
        .reverb (0.1f, 1.5f, 0.5f, 0.5f).reverbTone (250.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (1.2f))
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SWAY").mod (M::Macro2, pid::TremDepth, 0.4f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.25f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "r&b", "warm", "lush", "wide", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Night Plaza", "A dark pad for Latin trap: a square and a saw under a closed filter over a sine an octave down, with the Grains effect scattering a shadow of it behind. Hold minor chords low in the keyboard; ride the mod wheel to open the filter. M1 tone, M2 grains, M3 time, M4 space; hard notes are a little brighter.")
        .wave (A, "Analog Square", 0.0f, 0.4f)
        .wave (B, "Analog Saw", 0.0f, 0.25f).tune (B, 0, 0, -7.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP24, 650.0f, 0.2f, 0.0f, 0.4f)
        .lfo (1, LfoShape::sine(), Bars2, LfoMode::Free).mod (M::Lfo2, cut (0), oct (0.35f))
        .env (0, 0.01f, 1.0f, 0.9f, 0.4f)
        .voices (8)
        .dist (DistType::Tube, 0.2f, 0.4f)
        .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.2f)
        .grains (180.0f, 90.0f, 14.0f, 0.0f, 0.45f, 0.15f, 0.25f)
        .reverb (0.08f, 1.5f, 0.5f, 0.5f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::ModWheel, cut (0), oct (2.5f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "GRAINS").mod (M::Macro2, pid::GrainSpray, 0.3f).mod (M::Macro2, pid::GrainMix, 0.2f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.25f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "latin", "trap", "dark", "deep", "warm", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Chords: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Chords", "Romance Chords", "Soft, wide comping chords with an echo on the swung eighth, for romantic reggaeton and Latin R&B: three saws a few cents apart over a triangle, with a quiet sine a twelfth above for shine, opening gently on every chord. Play full voicings on the off-beats and let the echo answer them; they stop a third of a second after you let go. M1 tone, M2 width, M3 length, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Analog Saw", 0.0f, 0.35f).unison (A, 3, 0.07f, 0.6f, 0.35f)
        .wave (B, "Triangle", 0.0f, 0.45f)
        .wave (C, "Sine", 0.0f, 0.3f).tune (C, 1, 7)
        .filter (0, FT::LP24, 2200.0f, 0.25f, 0.0f, 0.45f)
        .env (1, 0.0f, 0.6f, 0.35f, 0.3f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.003f, 1.6f, 0.65f, 0.33f)
        .voices (8)
        .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.2f)
        .chorus (0.1f, 0.35f, 0.35f)
        .delay (QuarterT, 0.15f, 0.12f, DelayMode::Stereo).delayTone (300.0f, 4500.0f)
        .reverb (0.07f, 1.3f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.9f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WIDTH").mod (M::Macro2, detuneOf (A), 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "latin", "r&b", "soft", "warm", "wide", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel" });
}

} // namespace cnoidal::bank
