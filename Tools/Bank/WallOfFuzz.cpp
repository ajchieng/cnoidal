// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Wall of Fuzz", pack 9 of docs/presets-500-plan.md: the synth roles of shoegaze,
// blackgaze, dream pop, post-rock, slowcore, doom and drone metal and noise pop, and of the cloud
// rap and alternative R&B that borrow their walls. The bank's pads are clean and pure; none of
// them makes its weight from fuzz and density, shreds with a tremolo or doubles with the Pitch
// effect.
//
// Here the wall comes from density, not from reverb. Every sound starts at once and stops clean:
// the size comes from drive (the Fuzz Stack wave clips each voice on its own, so a chord keeps its
// notes instead of turning to mud; the Distortion effect glues the sum, mostly dark and in
// parallel), from Hyper, unison and chorus above 200 Hz, from the Tremolo, the Pitch effect and
// the Resonator. The wash these scenes are known for sits on M4, at zero by default. Each sound
// has a body layer (a sine, triangle or the sub at the root or an octave down) under the fuzz, the
// slow drift and the Tape effect of the polish recipe, a soft top, and a mono low end. Macros
// follow R8: M1 tone, M2 character, M3 time, M4 space (SUB on the basses).
//
// The brief, one line per sound (role, then behaviour):
//   Pad       Fuzz Wall (saws and Fuzz Stack into a dark hard clip, Hyper doubling), Glide Wall
//             (a fuzzy chord that dips into every chord and wobbles at random; bending spreads it),
//             Tremolo Shred (dense fuzz under a fast stereo tremolo in sixteenths), Reverse Pop
//             (each chord pops in backwards over 80 ms, then holds), Octave Grain (an octave-up
//             doubling from the Pitch effect under grainy fuzz), Feedback Halo (the Resonator rings
//             a fifth and an octave over a held chord, gone within a second; the wheel feeds it),
//             Velvet Noise (pink noise and a chord through Morph 24 and tape), Monolith (a sine and
//             sub folded by Sine Fold, an octave down through the Pitch effect)
//   Lead      Endless Line (speaks at once and holds; pressure adds the twelfth and a rectified
//             fuzz), Octave Fuzz (a rectifier's octave-up fuzz into warm tape), Howling Lead (a
//             howl that grows as the note is held and stops when you let go), Dive Lead (the wheel
//             dives the pitch two octaves)
//   Chords    Blown Fifth Chords (one key plays a root and fifth in fuzz), Sparkle Chords (bright,
//             chorused and phased, soft at the top), Push Chords (aftertouch pushes louder,
//             brighter and fuzzier)
//   Bass      Fuzz Floor (a fuzzed wave over a clean sub that skips the filter), Tar Bass (a
//             square sub and a sine folded by Sine Fold, slow vibrato), Woolly Bass (soft-clipped
//             fuzz through a ladder low-pass and tape)
//   Texture   Muffled Show (the wall heard through a closed Morph low-pass, a beat thumping through
//             it), Crash Bed (the Crash sample held by granular grains), Quiet Room (room tone
//             that feeds back on the note as it is held)
//   FX        Howl Rise (a feedback howl rising an octave to a cut), Reverse Wall (the wall
//             swelling backwards for a bar into silence)
//   Sequence  Tremolo Pulse (a chord through a square tremolo in dotted eighths), Delay Cascade
//             (each note multiplied into a tight burst of sixteenths: a delay, then synced grains)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // M3: the amp envelope's attack and release grow (solid at zero).
    Sound& lengthOnM3 (Sound& s, float attack = 0.2f, float release = 0.15f)
    {
        return s.macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Attack), attack).mod (M::Macro3, envP (0, EnvP::Release), release);
    }

    // M4: the wash these scenes are known for, off at zero: a dark, pre-delayed hall with its low
    // end cut, growing in size as it comes in.
    Sound& washOnM4 (Sound& s, float mix = 0.35f, float decay = 2.2f)
    {
        return s.reverb (0.0f, decay, 0.6f, 0.55f).reverbTone (250.0f, 7000.0f, 35.0f, 0.4f)
                .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, mix).mod (M::Macro4, pid::ReverbSize, 0.3f);
    }
}

void addWallOfFuzz (Bank& b)
{
    b.pack ("Wall of Fuzz");

    // =========================================================================================
    // Pad: speak within 60 ms, stop within 1.5 s and hold; the wash is on M4
    // =========================================================================================
    {
        auto& s = b.add ("Pad", "Fuzz Wall", "A wall of fuzz for shoegaze-leaning hip-hop and noise pop: saws and the Fuzz Stack wave driven into a hard clip with its middle scooped out, doubled wide by Hyper, over a strong sine an octave down. Hold big chords; it speaks at once, stays level and stops a third of a second after you let go, its size coming from density rather than a tail. M1 tone, M2 fuzz, M3 length, M4 the big reverb; hard notes and aftertouch are brighter, and the mod wheel drives it harder.")
            .wave (A, "Fuzz Stack", 0.8f, 0.55f).unison (A, 3, 0.12f, 0.6f, 0.8f)
            .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, 0, 0, 6.0f)
            .wave (C, "Sine", 0.0f, 0.7f).tune (C, -1)
            .filter (0, FT::LP24, 4200.0f, 0.12f, 0.15f, 0.35f)
            .env (1, 0.0f, 0.9f, 0.35f, 0.3f).mod (M::Env2, cut (0), oct (1.2f))
            .env (0, 0.004f, 0.9f, 0.7f, 0.32f)
            .voices (8)
            .dist (DistType::HardClip, 0.4f, 0.55f, 0.55f)
            .tape (0.04f, 0.03f, 0.35f, 0.0f, 0.25f)
            .hyper (0.3f, 0.2f, 5, 0.3f, 0.35f)
            .eq (1.0f, -6.0f, -2.0f, 700.0f, 120.0f, 6000.0f, 0.8f)
            .stereo (1.15f, 280.0f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Velocity, pos (A), 0.15f)
            .mod (M::Aftertouch, cut (0), oct (0.6f))
            .mod (M::ModWheel, pid::DistDrive, 0.3f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.2f)
            .macro (1, "FUZZ").mod (M::Macro2, pid::DistDrive, 0.35f).mod (M::Macro2, pid::DistMix, 0.35f).mod (M::Macro2, pos (A), 0.35f);
        lengthOnM3 (s);
        washOnM4 (s).tags ({ "hip-hop", "experimental", "dirty", "wide", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Pad", "Glide Wall", "A fuzzy chord that dips into every chord and wobbles as it holds, as if bent by hand, for dream pop and hazy R&B: the Fuzz Stack wave and a saw each wandering at random by a fifth of a semitone, over a steady triangle an octave down. Play slow chords; each one scoops in from below, and it stops a third of a second after you let go. M1 tone, M2 wobble, M3 length, M4 the big reverb; hard notes dip deeper and brighter, the pitch bend spreads the wall as it bends, and the mod wheel opens it.")
            .wave (A, "Fuzz Stack", 0.3f, 0.55f)
            .wave (B, "Saw", 0.0f, 0.3f).tune (B, 0, 0, -7.0f)
            .sub (SubShape::Triangle, -1, 0.4f)
            .filter (0, FT::LP12, 2400.0f, 0.1f, 0.2f, 0.4f)
            .env (1, 0.0f, 1.2f, 0.45f, 0.3f).mod (M::Env2, cut (0), oct (0.9f))
            .env (2, 0.0f, 0.28f, 0.0f, 0.1f).mod (M::Env3, pitch (A), -st (0.45f)).mod (M::Env3, pitch (B), -st (0.45f))
            .lfoHz (1, LfoShape::sine(), 1.1f).lfoRandom (1, true).mod (M::Lfo2, pitch (A), st (0.2f)).mod (M::Lfo2, pitch (B), st (0.25f))
            .env (0, 0.004f, 1.2f, 0.85f, 0.32f)
            .voices (8)
            .bend (2)
            .dist (DistType::Tube, 0.35f, 0.5f, 0.45f)
            .tape (0.08f, 0.04f, 0.35f, 0.0f, 0.3f)
            .chorus (0.25f, 0.4f, 0.4f, 9.0f, 0.1f)
            .eq (1.0f, -2.0f, -2.0f, 350.0f, 120.0f, 6000.0f, 0.9f)
            .stereo (1.1f, 200.0f)
            .mod (M::Velocity, envP (2, EnvP::Decay), 0.05f)
            .mod (M::Velocity, cut (0), oct (0.7f))
            .mod (M::PitchBend, pid::ChorusDepth, 0.4f)
            .mod (M::Aftertouch, cut (0), oct (0.5f))
            .mod (M::ModWheel, cut (0), oct (1.0f))
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.2f)
            .macro (1, "WOBBLE").mod (M::Macro2, lfoRate (1), 0.12f).mod (M::Macro2, envP (2, EnvP::Decay), 0.1f);
        lengthOnM3 (s);
        washOnM4 (s).tags ({ "pop", "r&b", "detuned", "dreamy", "dirty", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Pad", "Tremolo Shred", "Dense fuzz shredded by a fast stereo tremolo in sixteenths, locked to the tempo, dry: the tremolo-picked shimmer of blackgaze as a pad for dark hip-hop. Hold chords; the attack is bright and settles darker over a second and a half, and it stops a third of a second after you let go. M1 tone, M2 shred, M3 length, M4 the big reverb; hard notes are brighter and fuzzier, aftertouch opens it, and the mod wheel squares the tremolo off.")
            .wave (A, "Fuzz Stack", 0.7f, 0.5f).unison (A, 3, 0.1f, 0.6f, 0.8f)
            .wave (B, "Fuzz Stack", 0.35f, 0.25f).tune (B, 1, 0, 4.0f)
            .wave (C, "Triangle", 0.0f, 0.4f).tune (C, -1)
            .filter (0, FT::LP24, 2400.0f, 0.1f, 0.1f, 0.3f)
            .env (1, 0.0f, 1.6f, 0.2f, 0.3f).mod (M::Env2, cut (0), oct (1.6f))
            .env (0, 0.003f, 0.8f, 0.9f, 0.3f)
            .voices (8)
            .dist (DistType::HardClip, 0.25f, 0.4f, 0.45f)
            .tape (0.03f, 0.03f, 0.35f, 0.0f, 0.25f)
            .tremolo (Sixteenth, 0.72f, 0.45f, 0.5f)
            .eq (1.0f, -2.5f, -2.0f, 350.0f, 120.0f, 6000.0f, 0.9f)
            .stereo (1.1f, 200.0f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Velocity, pos (A), 0.2f)
            .mod (M::Aftertouch, cut (0), oct (0.6f))
            .mod (M::ModWheel, pid::TremShape, 0.5f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "SHRED").mod (M::Macro2, pid::TremDepth, 0.25f).mod (M::Macro2, pos (A), 0.25f);
        lengthOnM3 (s);
        washOnM4 (s).tags ({ "experimental", "hip-hop", "aggressive", "rhythmic", "dirty", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Pad", "Reverse Pop", "The reverse swell squeezed into 80 ms, for dream pop and cloud rap: each chord pops in backwards, a rush of air and a closed filter sucking up into the note, then holds solid on fuzz and saws over a sine an octave down. Play chords on the beat, with the pop landing where you play; it stops a third of a second after you let go. M1 tone, M2 the suck of air, M3 length, M4 the big reverb; hard notes pop brighter, aftertouch opens it, and the mod wheel drives the fuzz.")
            .wave (A, "Fuzz Stack", 0.7f, 0.55f)
            .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, 0, 0, -5.0f)
            .sub (SubShape::Sine, -1, 0.4f)
            .noise (NoiseType::Pink, 0.0f, 0.2f)
            .env (0, 0.04f, 0.08f, 0.85f, 0.3f).envShape (0, 0.5f, -0.4f, -0.45f)
            .filter (0, FT::LP24, 1800.0f, 0.2f, 0.1f, 0.35f)
            .env (1, 0.08f, 0.5f, 0.45f, 0.3f).envShape (1, 0.7f, -0.4f, -0.45f).mod (M::Env2, cut (0), oct (2.2f))
            .env (2, 0.075f, 0.02f, 0.0f, 0.02f).envShape (2, 0.8f, 0.0f, 0.0f).mod (M::Env3, pid::NoiseLevel, 0.35f)
            .voices (8)
            .dist (DistType::HardClip, 0.28f, 0.5f, 0.4f)
            .tape (0.04f, 0.03f, 0.35f, 0.0f, 0.25f)
            .chorus (0.2f, 0.35f, 0.35f, 8.0f, 0.1f)
            .eq (1.0f, -2.0f, -2.0f, 350.0f, 120.0f, 6000.0f, 0.9f)
            .stereo (1.1f, 200.0f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Aftertouch, cut (0), oct (0.6f))
            .mod (M::ModWheel, pid::DistDrive, 0.3f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.2f)
            .macro (1, "SUCK").mod (M::Macro2, envP (2, EnvP::Attack), 0.08f).mod (M::Macro2, envP (1, EnvP::Attack), 0.08f);
        lengthOnM3 (s, 0.1f);
        washOnM4 (s).tags ({ "pop", "hip-hop", "dreamy", "dirty", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Pad", "Octave Grain", "Grainy fuzz with an octave-up double beneath it, from the Pitch effect's short grains, for dream pop and slow R&B: the Fuzz Stack wave clipped hard in two voices, its middle scooped out, over a strong sine an octave down, soft-clipped after the doubling. Hold chords in the middle of the keys; it speaks at once and stops a third of a second after you let go. M1 tone, M2 grain, M3 length, M4 a shimmer (the octave feeding back into a big reverb); hard notes are brighter, and aftertouch and the mod wheel bring up the octave.")
            .wave (A, "Fuzz Stack", 0.9f, 0.55f).unison (A, 2, 0.08f, 0.5f, 0.7f)
            .wave (C, "Sine", 0.0f, 0.7f).tune (C, -1)
            .filter (0, FT::LP24, 2200.0f, 0.1f, 0.1f, 0.35f)
            .env (1, 0.0f, 1.2f, 0.3f, 0.3f).mod (M::Env2, cut (0), oct (1.0f))
            .env (0, 0.004f, 1.0f, 0.88f, 0.32f)
            .voices (8)
            .pitchFx (12, 0.5f, 0.0f, 0.55f, 35.0f, 0.0f)
            .dist (DistType::SoftClip, 0.45f, 0.6f, 0.4f)
            .tape (0.04f, 0.03f, 0.35f, 0.0f, 0.25f)
            .eq (1.0f, -6.0f, -2.0f, 700.0f, 120.0f, 6000.0f, 0.8f)
            .stereo (1.1f, 200.0f)
            .fxFirst ({ Fx::Pitch, Fx::Distortion })
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Velocity, pos (A), 0.15f)
            .mod (M::Aftertouch, pid::PitchMix, 0.25f)
            .mod (M::ModWheel, pid::PitchMix, 0.3f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "GRAIN").mod (M::Macro2, pid::PitchGrain, -0.3f).mod (M::Macro2, pid::DistDrive, 0.2f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Attack), 0.2f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
            .reverb (0.0f, 2.4f, 0.65f, 0.5f).reverbTone (250.0f, 8000.0f, 35.0f, 0.5f)
            .macro (3, "SHIMMER").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::PitchFb, 0.35f);
        s.tags ({ "pop", "r&b", "dreamy", "gritty", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Pad", "Feedback Halo", "A held chord that sets the Resonator ringing a fifth and an octave above each note, like an amp starting to feed back, gone within a second of letting go: warm fuzz and a triangle an octave up over a sine an octave down. Hold chords; the halo rings while you hold and dies away as you let go. M1 tone, M2 halo, M3 length, M4 the big reverb; hard notes are brighter, aftertouch opens it, and the mod wheel lets the halo feed back for seconds.")
            .wave (A, "Fuzz Stack", 0.25f, 0.5f)
            .wave (B, "Triangle", 0.0f, 0.25f).tune (B, 1, 0, 3.0f)
            .sub (SubShape::Sine, -1, 0.4f)
            .filter (0, FT::LP24, 2400.0f, 0.1f, 0.1f, 0.35f)
            .env (1, 0.0f, 1.0f, 0.35f, 0.3f).mod (M::Env2, cut (0), oct (1.0f))
            .env (0, 0.004f, 1.0f, 0.85f, 0.3f)
            .voices (8)
            .dist (DistType::Tube, 0.35f, 0.5f, 0.5f)
            .tape (0.04f, 0.03f, 0.35f, 0.0f, 0.25f)
            .resonator (ResoChord::Fifth, 0.55f, 0.65f, 0.35f)
            .eq (1.0f, -2.0f, -2.5f, 350.0f, 120.0f, 6000.0f, 0.9f)
            .stereo (1.1f, 200.0f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Velocity, pid::ResoBright, 0.2f)
            .mod (M::Aftertouch, cut (0), oct (0.6f))
            .mod (M::ModWheel, pid::ResoDecay, 0.35f).mod (M::ModWheel, pid::ResoMix, 0.25f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pid::ResoBright, 0.25f)
            .macro (1, "HALO").mod (M::Macro2, pid::ResoMix, 0.3f).mod (M::Macro2, pid::ResoDecay, 0.1f).mod (M::Macro2, pid::StereoOut, -0.12f);
        lengthOnM3 (s);
        washOnM4 (s).tags ({ "ambient", "hip-hop", "warm", "metallic", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Pad", "Velvet Noise", "Noise-pop warmth: pink noise and a soft Fuzz Stack chord through one Morph 24 filter that follows the keys, saturated by tape, over a triangle an octave down. Hold chords; the filter opens at the start and settles, and it stops a third of a second after you let go. M1 tone, M2 noise, M3 length, M4 the big reverb; hard notes open it further, aftertouch brightens it, and the mod wheel morphs the filter towards a band-pass.")
            .wave (A, "Fuzz Stack", 0.15f, 0.5f)
            .wave (B, "Triangle", 0.0f, 0.4f).tune (B, -1)
            .noise (NoiseType::Pink, 0.28f, -0.2f)
            .filter (0, FT::Morph24, 1500.0f, 0.3f, 0.2f, 0.6f).morph (0, 0.25f).gain (0, 4.0f)
            .env (1, 0.0f, 1.4f, 0.25f, 0.3f).mod (M::Env2, cut (0), oct (1.2f)).mod (M::Env2, morphOf (0), 0.15f)
            .env (0, 0.005f, 1.0f, 0.9f, 0.3f)
            .voices (8)
            .tape (0.15f, 0.08f, 0.6f, 0.04f, 0.35f)
            .chorus (0.2f, 0.3f, 0.35f, 9.0f, 0.1f)
            .eq (1.0f, -2.0f, -2.5f, 350.0f, 120.0f, 6000.0f, 0.9f)
            .stereo (1.1f, 200.0f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Aftertouch, cut (0), oct (0.6f))
            .mod (M::ModWheel, morphOf (0), 0.4f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.3f)
            .macro (1, "NOISE").mod (M::Macro2, pid::NoiseLevel, 0.2f).mod (M::Macro2, pid::TapeSat, 0.3f);
        lengthOnM3 (s);
        washOnM4 (s).tags ({ "pop", "lo-fi", "warm", "noisy", "vintage", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Pad", "Monolith", "A massive, low drone pad for slow, heavy beats: a sine and a sub an octave down folded by Sine Fold, the folds slowly turning over, then doubled an octave down by the Pitch effect. Hold single notes or fifths low on the keys; it speaks at once and stops a third of a second after you let go. M1 tone, M2 fold, M3 length, M4 the big reverb; hard notes fold harder, aftertouch opens it, and the mod wheel brings up the octave below.")
            .wave (A, "Sine", 0.0f, 0.55f)
            .wave (B, "Fuzz Stack", 0.2f, 0.3f)
            .sub (SubShape::Sine, -1, 0.35f)
            .filter (0, FT::LP24, 1800.0f, 0.1f, 0.0f, 0.3f)
            .env (0, 0.005f, 1.0f, 0.9f, 0.32f)
            .voices (8)
            .dist (DistType::SineFold, 0.28f, 0.65f, 0.5f)
            .lfo (1, LfoShape::triangle(), Bar1).mod (M::Lfo2, pid::DistDrive, 0.08f)
            .pitchFx (-12, 0.35f, 0.0f, 0.4f, 90.0f, 0.0f)
            .tape (0.03f, 0.02f, 0.4f, 0.0f, 0.25f)
            .eq (1.0f, -2.0f, -2.5f, 320.0f, 110.0f, 5000.0f, 0.9f)
            .stereo (1.0f, 200.0f)
            .mod (M::Velocity, pid::DistDrive, 0.12f)
            .mod (M::Velocity, cut (0), oct (0.6f))
            .mod (M::Aftertouch, cut (0), oct (0.6f))
            .mod (M::ModWheel, pid::PitchMix, 0.3f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "FOLD").mod (M::Macro2, pid::DistDrive, 0.25f).mod (M::Macro2, pos (B), 0.3f).mod (M::Macro2, pid::StereoOut, -0.06f);
        lengthOnM3 (s);
        washOnM4 (s).tags ({ "hip-hop", "experimental", "deep", "dark", "aggressive", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    // =========================================================================================
    // Lead: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    {
        auto& s = b.add ("Lead", "Endless Line", "An endless lead that speaks at once and holds for as long as you do, for slow, heavy R&B and hip-hop: the Fuzz Stack wave over a triangle an octave down, gliding between overlapping notes. Press harder into a held note and the twelfth and a rectified fuzz come up with the pressure, note by note on an MPE controller, where sliding up the key opens it; let go and it stops in a fifth of a second. M1 tone, M2 fuzz, M3 length, M4 space; hard notes are brighter, and the mod wheel adds vibrato.")
            .wave (A, "Fuzz Stack", 0.35f, 0.6f)
            .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7)
            .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1)
            .mono (0.04f, true, true)
            .filter (0, FT::LP24, 2600.0f, 0.15f, 0.2f, 0.3f)
            .env (1, 0.0f, 0.6f, 0.5f, 0.2f).mod (M::Env2, cut (0), oct (0.8f))
            .env (0, 0.002f, 0.5f, 1.0f, 0.18f)
            .dist (DistType::Rectify, 0.6f, 0.0f, 0.4f)
            .tape (0.03f, 0.03f, 0.4f, 0.0f, 0.25f)
            .eq (0.0f, -1.5f, -4.0f, 400.0f, 120.0f, 5000.0f, 0.9f)
            .delay (EighthD, 0.25f, 0.0f)
            .reverb (0.0f, 1.6f, 0.5f, 0.55f).reverbTone (250.0f, 7000.0f, 30.0f, 0.4f)
            .mod (M::Aftertouch, pid::DistMix, 0.6f).mod (M::Aftertouch, level (B), 0.35f)
            .set (pid::MpeOn, 1.0f)
            .mod (M::Slide, cut (0), oct (1.0f))
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Velocity, pos (A), 0.15f)
            .wheelVibrato (18.0f, 5.5f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "FUZZ").mod (M::Macro2, pid::DistMix, 0.4f).mod (M::Macro2, pos (A), 0.3f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
            .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f).mod (M::Macro4, pid::ReverbMix, 0.25f);
        s.tags ({ "r&b", "hip-hop", "gritty", "smooth", "mono", "mpe", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Lead", "Octave Fuzz", "An octave-up fuzz lead: the Fuzz Stack wave through a rectifier, which folds every cycle up an octave into a hard, singing buzz, then warm tape, over a clean sine at the note that skips the filter; a low-pass after the rectifier opens at the strike and settles over the first second, while the fuzz underneath thickens. Play single lines high on the keys; it speaks at once and stops a fifth of a second after you let go. M1 tone, M2 octave, M3 length, M4 space; hard notes are brighter, aftertouch adds more of the octave, and the mod wheel adds vibrato.")
            .wave (A, "Fuzz Stack", 0.2f, 0.6f)
            .wave (C, "Sine", 0.0f, 0.3f).direct (C)
            .mono (0.03f, true, true)
            .filter (0, FT::LP12, 2400.0f, 0.15f, 0.0f, 0.4f)
            .env (1, 0.0f, 0.5f, 0.4f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
            .env (2, 0.8f, 0.1f, 1.0f, 0.1f).mod (M::Env3, pos (A), 0.45f)
            .env (0, 0.002f, 0.6f, 0.9f, 0.18f)
            .dist (DistType::Rectify, 0.7f, 0.75f, 0.35f)
            .fxFilter (FT::LP24, 3000.0f, 0.2f, 1.0f)
            .env (3, 0.0f, 0.9f, 0.0f, 0.2f).mod (M::Env4, pid::FxfCutoff, oct (1.3f))
            .tape (0.03f, 0.02f, 0.6f, 0.0f, 0.3f)
            .eq (0.0f, -1.5f, -4.5f, 400.0f, 120.0f, 5000.0f, 0.9f)
            .delay (Eighth, 0.25f, 0.0f)
            .reverb (0.0f, 1.6f, 0.5f, 0.55f).reverbTone (250.0f, 7000.0f, 30.0f, 0.4f)
            .stereo (1.0f, 150.0f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Aftertouch, pid::DistMix, 0.25f)
            .wheelVibrato (20.0f, 5.6f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.25f)
            .macro (1, "OCTAVE").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, level (C), -0.15f).mod (M::Macro2, pid::StereoOut, -0.1f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
            .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f).mod (M::Macro4, pid::ReverbMix, 0.25f);
        s.tags ({ "experimental", "hip-hop", "aggressive", "gritty", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Lead", "Howling Lead", "A lead that turns into a feedback howl as the note is held: the Resonator and a twelfth above come up over two seconds, as an amp does when you lean into it, over the Fuzz Stack wave and a triangle an octave down. Hold long notes and let them howl; the howl stops when you let go, a fifth of a second later. M1 tone, M2 how fast it howls, M3 length, M4 space; hard notes are brighter, pressure pushes the howl (per note on an MPE controller, where sliding up the key brings in the twelfth), and the mod wheel adds vibrato.")
            .wave (A, "Fuzz Stack", 0.4f, 0.55f)
            .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7)
            .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1)
            .mono (0.05f, true, true)
            .filter (0, FT::LP24, 1800.0f, 0.15f, 0.15f, 0.3f)
            .env (0, 0.002f, 0.5f, 0.95f, 0.18f)
            .env (2, 1.6f, 0.1f, 1.0f, 0.08f).envShape (2, 0.4f, 0.0f, -0.5f)
            .mod (M::Env3, level (B), 0.3f).mod (M::Env3, pid::ResoMix, 0.45f).mod (M::Env3, cut (0), oct (0.8f))
            .resonator (ResoChord::Octave, 1.2f, 0.7f, 0.0f)
            .dist (DistType::HardClip, 0.3f, 0.5f, 0.45f)
            .tape (0.03f, 0.03f, 0.4f, 0.0f, 0.25f)
            .eq (0.0f, -1.5f, -2.5f, 400.0f, 120.0f, 5500.0f, 0.9f)
            .reverb (0.0f, 1.6f, 0.5f, 0.55f).reverbTone (250.0f, 7000.0f, 30.0f, 0.4f)
            .stereo (1.0f, 250.0f)
            .set (pid::MpeOn, 1.0f)
            .mod (M::Slide, level (B), 0.2f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Aftertouch, pid::ResoMix, 0.25f)
            .wheelVibrato (16.0f, 5.2f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.2f)
            .macro (1, "HOWL").mod (M::Macro2, envP (2, EnvP::Attack), -0.15f).mod (M::Macro2, pid::ResoBright, 0.2f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
            .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.2f);
        s.tags ({ "experimental", "cinematic", "evolving", "aggressive", "mono", "mpe", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    {
        auto& s = b.add ("Lead", "Dive Lead", "A fuzz lead the mod wheel dives down two octaves, for the bent, collapsing lines of noise pop and heavy hip-hop: the Fuzz Stack wave and a saw hard-clipped over a sine an octave down. Play a line, then pull the wheel to drop a held note into the floor and push it back to climb out; it stops a fifth of a second after you let go. M1 tone, M2 fuzz, M3 length, M4 space; hard notes are brighter and aftertouch opens it.")
            .wave (A, "Fuzz Stack", 0.5f, 0.55f)
            .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, 0, 0, 8.0f)
            .wave (C, "Sine", 0.0f, 0.3f).tune (C, -1)
            .mono (0.03f, true, true)
            .filter (0, FT::LP24, 2800.0f, 0.15f, 0.2f, 0.35f)
            .env (1, 0.0f, 0.5f, 0.45f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
            .env (0, 0.002f, 0.5f, 0.95f, 0.18f)
            .dist (DistType::HardClip, 0.35f, 0.6f, 0.45f)
            .tape (0.03f, 0.03f, 0.4f, 0.0f, 0.25f)
            .eq (0.0f, -1.5f, -2.5f, 400.0f, 120.0f, 5500.0f, 0.9f)
            .delay (QuarterD, 0.25f, 0.0f)
            .reverb (0.0f, 1.6f, 0.5f, 0.55f).reverbTone (250.0f, 7000.0f, 30.0f, 0.4f)
            .mod (M::ModWheel, pitch (A), -st (24.0f)).mod (M::ModWheel, pitch (B), -st (24.0f)).mod (M::ModWheel, pitch (C), -st (24.0f))
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Aftertouch, cut (0), oct (0.8f))
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "FUZZ").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pos (A), 0.3f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
            .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f).mod (M::Macro4, pid::ReverbMix, 0.25f);
        s.tags ({ "pop", "hip-hop", "aggressive", "dirty", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });
    }

    // =========================================================================================
    // Chords: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    {
        auto& s = b.add ("Chords", "Blown Fifth Chords", "Root-and-fifth power chords in fuzz from one key, for heavy hip-hop and slowcore: two Fuzz Stack waves a fifth apart and a sine an octave down, hard-clipped together, with a firm pick of attack. Play single keys or octaves and let them ring; they stop a sixth of a second after you let go. M1 tone, M2 fuzz, M3 length, M4 space; hard notes bite harder and brighter, and aftertouch opens them.")
            .wave (A, "Fuzz Stack", 0.55f, 0.5f)
            .wave (B, "Fuzz Stack", 0.55f, 0.42f).tune (B, 0, 7)
            .wave (C, "Sine", 0.0f, 0.25f).tune (C, -1)
            .filter (0, FT::LP24, 2400.0f, 0.15f, 0.15f, 0.35f)
            .filter (1, FT::HP24, 62.0f, 0.1f)
            .env (1, 0.0f, 0.35f, 0.4f, 0.15f).mod (M::Env2, cut (0), oct (1.3f))
            .env (0, 0.002f, 0.6f, 0.8f, 0.16f)
            .voices (8)
            .dist (DistType::HardClip, 0.3f, 0.6f, 0.4f)
            .transient (0.35f, 0.0f)
            .tape (0.03f, 0.02f, 0.4f, 0.0f, 0.25f)
            .chorus (0.2f, 0.35f, 0.35f, 8.0f, 0.1f)
            .eq (0.0f, 2.0f, -2.5f, 250.0f, 110.0f, 5500.0f, 0.8f)
            .stereo (1.1f, 200.0f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Velocity, pos (A), 0.2f)
            .mod (M::Aftertouch, cut (0), oct (0.6f))
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "FUZZ").mod (M::Macro2, pid::DistDrive, 0.35f).mod (M::Macro2, pos (A), 0.3f).mod (M::Macro2, pos (B), 0.3f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
            .reverb (0.0f, 1.8f, 0.55f, 0.55f).reverbTone (250.0f, 7000.0f, 30.0f, 0.4f)
            .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.2f);
        s.tags ({ "hip-hop", "experimental", "aggressive", "punchy", "wavetable", "velocity", "aftertouch" });
    }

    {
        auto& s = b.add ("Chords", "Sparkle Chords", "Bright, sparkling chords for dream pop and R&B: a lightly fuzzed wave in three voices and a glint an octave up that strikes and fades, chorused and turned by a slow phaser, over a sine an octave down, soft at the very top. Voice wide chords with the root low; they speak at once and stop a third of a second after you let go. M1 tone, M2 sparkle, M3 length, M4 space; hard notes glint brighter, and aftertouch opens them.")
            .wave (A, "Fuzz Stack", 0.08f, 0.45f).unison (A, 3, 0.1f, 0.6f, 0.4f)
            .wave (B, "Triangle", 0.0f, 0.15f).tune (B, 1, 0, 5.0f)
            .wave (C, "Sine", 0.0f, 0.25f).tune (C, -1)
            .filter (0, FT::LP12, 4200.0f, 0.1f, 0.0f, 0.4f)
            .filter (1, FT::HP24, 62.0f, 0.1f)
            .env (1, 0.0f, 0.4f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
            .env (2, 0.0f, 0.35f, 0.0f, 0.1f).mod (M::Env3, level (B), 0.3f)
            .env (0, 0.002f, 1.2f, 0.7f, 0.3f)
            .voices (8)
            .dist (DistType::Tube, 0.2f, 0.4f, 0.6f)
            .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.2f)
            .chorus (0.25f, 0.5f, 0.45f, 9.0f, 0.15f)
            .phaser (0.35f, 0.35f, 0.5f, 1600.0f, 0.35f, 0.2f)
            .stereo (0.7f, 200.0f)
            .mod (M::Velocity, envP (2, EnvP::Decay), 0.05f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Aftertouch, cut (0), oct (0.6f))
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.15f)
            .macro (1, "SPARKLE").mod (M::Macro2, pid::PhaserDepth, 0.3f).mod (M::Macro2, envP (2, EnvP::Decay), 0.1f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
            .reverb (0.0f, 1.8f, 0.55f, 0.5f).reverbTone (250.0f, 8000.0f, 30.0f, 0.4f)
            .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.2f);
        s.tags ({ "pop", "r&b", "bright", "lush", "wide", "wavetable", "velocity", "aftertouch" });
    }

    {
        auto& s = b.add ("Chords", "Push Chords", "The crescendo is yours: dark, warm fuzz chords that speak at once, and aftertouch pushes them louder, brighter and fuzzier, as a band leans into the last chorus. A Fuzz Stack wave and a saw through a resonant ladder low-pass, over a strong triangle an octave down, with a short bite at the front. Hold chords and press into them; they stop a quarter of a second after you let go. M1 tone, M2 fuzz, M3 length, M4 space; hard notes bite brighter.")
            .wave (A, "Fuzz Stack", 0.2f, 0.45f)
            .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, 0, 0, -6.0f)
            .wave (C, "Triangle", 0.0f, 0.6f).tune (C, -1)
            .filter (0, FT::LadderLP24, 900.0f, 0.5f, 0.1f, 0.4f)
            .filter (1, FT::HP24, 75.0f, 0.1f)
            .env (1, 0.0f, 0.3f, 0.2f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
            .env (0, 0.002f, 0.8f, 0.75f, 0.25f)
            .voices (8)
            .dist (DistType::HardClip, 0.15f, 0.5f, 0.45f)
            .tape (0.03f, 0.02f, 0.4f, 0.0f, 0.25f)
            .chorus (0.2f, 0.35f, 0.35f, 8.0f, 0.1f)
            .eq (1.0f, -2.0f, -2.0f, 350.0f, 120.0f, 6000.0f, 0.9f)
            .stereo (1.1f, 200.0f)
            .mod (M::Aftertouch, cut (0), oct (2.0f))
            .mod (M::Aftertouch, pos (A), 0.5f)
            .mod (M::Aftertouch, filterParam (0, FltP::Level), 0.17f)
            .mod (M::Aftertouch, pid::DistDrive, 0.35f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "FUZZ").mod (M::Macro2, pid::DistDrive, 0.35f).mod (M::Macro2, pos (A), 0.3f).mod (M::Macro2, pid::StereoOut, -0.13f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
            .reverb (0.0f, 1.8f, 0.55f, 0.55f).reverbTone (250.0f, 7000.0f, 30.0f, 0.4f)
            .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.2f);
        s.tags ({ "hip-hop", "r&b", "warm", "dirty", "wavetable", "velocity", "aftertouch" });
    }

    // =========================================================================================
    // Bass: speak within 10 ms, stop within 0.8 s; no reverb, mono low end, M4 SUB
    // =========================================================================================
    b.add ("Bass", "Fuzz Floor", "A fuzzed bass over a clean sub for heavy, slow hip-hop: the Fuzz Stack wave clipped hard and kept dark, with its lowest octave cut away, over a sine sub at the note that skips the filter and stays clean. Play low, held notes; each one bites and settles, and stops a tenth of a second after you let go. M1 tone, M2 fuzz, M3 length, M4 sub; hard notes bite brighter, and aftertouch and the mod wheel open the fuzz.")
        .wave (A, "Fuzz Stack", 0.75f, 0.6f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.7f, true)
        .mono (0.0f, false)
        .filter (0, FT::LP24, 900.0f, 0.15f, 0.35f, 0.4f)
        .filter (1, FT::HP12, 110.0f, 0.1f)
        .env (1, 0.0f, 0.22f, 0.25f, 0.1f).mod (M::Env2, cut (0), oct (1.6f))
        .env (0, 0.001f, 0.6f, 0.9f, 0.12f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .eq (1.0f, -1.5f, -3.0f, 300.0f, 90.0f, 5000.0f, 0.9f)
        .stereo (1.0f, 150.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FUZZ").mod (M::Macro2, pos (A), 0.25f).mod (M::Macro2, driveOf (0), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.12f)
        .tags ({ "hip-hop", "trap", "dirty", "sub", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Bass", "Tar Bass", "A heavy, tarry drone bass for slow, doom-weighted beats: a sine and a square sub an octave down folded together by Sine Fold, the folds biting at the start and settling, with a slow vibrato creeping in on held notes. Play low and let notes hang; each stops a fifth of a second after you let go. M1 tone, M2 fold, M3 length, M4 sub; hard notes fold harder, aftertouch opens it, and the mod wheel deepens the vibrato.")
        .wave (A, "Sine", 0.0f, 0.6f).phase (A, 0.0f, 0.0f)
        .wave (B, "Fuzz Stack", 0.3f, 0.22f).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Square, -1, 0.3f)
        .mono (0.0f, false)
        .filter (0, FT::LP24, 1400.0f, 0.15f, 0.0f, 0.4f)
        .env (0, 0.001f, 0.6f, 0.9f, 0.2f)
        .env (1, 0.0f, 0.4f, 0.0f, 0.1f).mod (M::Env2, pid::DistDrive, 0.15f).mod (M::Env2, cut (0), oct (0.8f))
        .dist (DistType::SineFold, 0.3f, 0.7f, 0.45f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .eq (1.0f, -1.5f, -3.0f, 300.0f, 90.0f, 5000.0f, 0.9f)
        .stereo (1.0f, 150.0f)
        .autoVibrato (9.0f, 3.2f, 0.3f, 0.6f)
        .mod (M::Velocity, pid::DistDrive, 0.1f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .mod (M::Lfo3, pitch (A), st (0.25f), M::ModWheel).mod (M::Lfo3, pitch (B), st (0.25f), M::ModWheel)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FOLD").mod (M::Macro2, pid::DistDrive, 0.25f).mod (M::Macro2, pos (B), 0.3f).mod (M::Macro2, pid::StereoOut, -0.14f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.18f)
        .tags ({ "hip-hop", "experimental", "dark", "deep", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Bass", "Woolly Bass", "A soft, woolly fuzz bass for slow, heavy R&B and the low end of a wall: the Fuzz Stack wave and a sine sub soft-clipped hard, its middle scooped out around 1 kHz, through a ladder low-pass that bites and closes, warmed by tape. Play round, held notes; each one speaks at once and stops a tenth of a second after you let go. M1 tone, M2 fuzz, M3 length, M4 sub; hard notes open brighter, aftertouch opens it, and the mod wheel adds drive.")
        .wave (A, "Fuzz Stack", 0.25f, 0.55f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.5f)
        .mono (0.0f, false)
        .filter (0, FT::LadderLP24, 2000.0f, 0.2f, 0.3f, 0.5f)
        .env (1, 0.0f, 0.3f, 0.3f, 0.1f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.001f, 0.6f, 0.9f, 0.12f)
        .dist (DistType::SoftClip, 0.6f, 0.8f, 0.5f)
        .tape (0.02f, 0.02f, 0.6f, 0.0f, 0.3f)
        .eq (1.0f, -9.0f, -3.0f, 1000.0f, 90.0f, 5000.0f, 1.0f)
        .stereo (1.0f, 150.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .mod (M::ModWheel, pid::DistDrive, 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FUZZ").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.18f)
        .tags ({ "r&b", "hip-hop", "warm", "soft", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Texture: speak within 150 ms, stop within 2.5 s and hold
    // =========================================================================================
    {
        auto& s = b.add ("Texture", "Muffled Show", "A band heard from outside the venue: the wall of fuzz through a closed Morph low-pass, the beat thumping through it on every quarter note, locked to the tempo. Hold a chord under a verse or an intro; it stops a second after you let go. M1 how far the door is open, M2 fuzz, M3 length, M4 space.")
            .wave (A, "Fuzz Stack", 0.75f, 0.5f).unison (A, 4, 0.15f, 0.6f, 0.9f)
            .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, -1, 0, 5.0f)
            .noise (NoiseType::Pink, 0.12f, 0.0f)
            .filter (0, FT::LP24, 5000.0f, 0.1f, 0.2f, 0.2f)
            .env (0, 0.03f, 0.5f, 0.9f, 0.6f)
            .voices (8)
            .dist (DistType::HardClip, 0.4f, 0.7f, 0.5f)
            .fxFilter (FT::Morph24, 380.0f, 0.35f, 1.0f, 0.15f)
            .lfo (1, LfoShape::pulseDecay(), Quarter, LfoMode::Free).modUni (M::Lfo2, pid::FxfCutoff, oct (0.8f))
            .hyper (0.35f, 0.3f, 5, 0.3f, 0.35f)
            .tape (0.08f, 0.05f, 0.4f, 0.03f, 0.3f)
            .stereo (1.2f, 280.0f)
            .drift (0)
            .macro (0, "DOOR").mod (M::Macro1, pid::FxfCutoff, oct (2.0f))
            .macro (1, "FUZZ").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pos (A), 0.2f);
        lengthOnM3 (s, 0.2f, 0.12f);
        washOnM4 (s, 0.3f).tags ({ "experimental", "lo-fi", "dark", "rhythmic", "wavetable" });
    }

    {
        auto& s = b.add ("Texture", "Crash Bed", "The Crash sample held by granular grains into a cymbal bed that speaks at once and never decays, the wash of a wall's cymbals without the wall, with a soft triangle an octave down under it. Hold a chord under a build or a last chorus; it blooms bright and settles over a second and a half, darkens as it goes lower, and stops a second after you let go. M1 tone, M2 scatter, M3 length, M4 space.")
            .grain (A, "Crash", 0.2f, 0.12f, 60.0f, 1.0f).cloud (A, 0.25f, 0.02f, 0.0f, 0.8f, 0.0f, 0.5f)
            .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1)
            .filter (0, FT::LP24, 3600.0f, 0.1f, 0.0f, 0.3f).gain (0, 6.0f)
            .env (1, 0.0f, 1.5f, 0.0f, 0.5f).mod (M::Env2, cut (0), oct (1.0f))
            .lfoHz (1, LfoShape::triangle(), 0.15f).mod (M::Lfo2, pos (A), 0.1f)
            .env (0, 0.005f, 0.5f, 0.85f, 0.6f)
            .voices (8)
            .tape (0.05f, 0.04f, 0.4f, 0.0f, 0.35f)
            .eq (0.0f, -1.5f, -5.0f, 400.0f, 120.0f, 5000.0f, 0.9f)
            .stereo (1.2f, 200.0f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
            .macro (1, "SCATTER").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.4f).mod (M::Macro2, oscParam (A, OscP::GrnSize), 0.1f);
        lengthOnM3 (s, 0.2f, 0.12f);
        washOnM4 (s, 0.3f).tags ({ "ambient", "cinematic", "noisy", "metallic", "granular" });
    }

    {
        auto& s = b.add ("Texture", "Quiet Room", "The tone of a quiet room with an amp left on: low room noise and a faint hum at the note, which slowly feeds back into a ringing tone as a note is held. Hold one note or a chord under a quiet section; the ring grows for three seconds and stops within a second of letting go. M1 tone, M2 how far it feeds back, M3 length, M4 space.")
            .noise (NoiseType::Brown, 0.9f, 0.3f, false, 0.0f)
            .wave (A, "Sine", 0.0f, 0.35f)
            .wave (C, "Fuzz Stack", 0.1f, 0.0f).tune (C, 1)
            .filter (0, FT::BP12, 1200.0f, 0.4f, 0.0f, 0.8f).gain (0, 6.0f)
            .env (0, 0.02f, 0.3f, 1.0f, 0.5f)
            .env (2, 3.0f, 0.1f, 1.0f, 0.3f).envShape (2, 0.5f, 0.0f, -0.5f)
            .mod (M::Env3, level (C), 0.15f).mod (M::Env3, pid::ResoMix, 0.3f)
            .voices (8)
            .resonator (ResoChord::Octave, 0.9f, 0.5f, 0.05f)
            .tape (0.05f, 0.04f, 0.4f, 0.03f, 0.3f)
            .stereo (1.1f, 280.0f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pid::ResoBright, 0.3f)
            .macro (1, "FEEDBACK").mod (M::Macro2, pid::ResoDecay, 0.15f).mod (M::Macro2, level (C), 0.1f);
        lengthOnM3 (s, 0.2f, 0.12f);
        washOnM4 (s, 0.3f).tags ({ "ambient", "experimental", "eerie", "noisy", "wavetable" });
    }

    // =========================================================================================
    // FX: no limits; the gesture is the sound
    // =========================================================================================
    {
        auto& s = b.add ("FX", "Howl Rise", "A feedback howl rising an octave over three and a half seconds, brighter and more ringing as it climbs, then cut dead at the top, into a drop. Hold one note that long before the drop; it cuts by itself. M1 tone, M2 ring, M3 length, M4 space.")
            .wave (A, "Fuzz Stack", 0.3f, 0.5f)
            .wave (C, "Sine", 0.0f, 0.3f).tune (C, -1)
            .noise (NoiseType::Pink, 0.2f, 0.0f)
            .filter (0, FT::LP24, 900.0f, 0.2f, 0.2f, 0.3f)
            .env (0, 0.02f, 0.02f, 0.0f, 0.05f).e (0, EnvP::Hold, 3.5f)
            .env (1, 3.5f, 0.02f, 0.0f, 0.05f).envShape (1, 0.5f, 0.0f, 0.0f)
            .mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (C), st (12.0f)).mod (M::Env2, cut (0), oct (3.0f)).mod (M::Env2, pid::ResoMix, 0.5f)
            .resonator (ResoChord::Fifth, 1.0f, 0.75f, 0.05f)
            .dist (DistType::HardClip, 0.3f, 0.6f, 0.5f)
            .tape (0.05f, 0.04f, 0.4f, 0.0f, 0.3f)
            .stereo (1.1f, 200.0f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "RING").mod (M::Macro2, pid::ResoBright, 0.2f).mod (M::Macro2, pid::ResoDecay, 0.1f)
            .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Hold), 0.1f).mod (M::Macro3, envP (1, EnvP::Attack), 0.1f);
        washOnM4 (s, 0.3f).tags ({ "cinematic", "experimental", "aggressive", "evolving", "wavetable" });
    }

    {
        auto& s = b.add ("FX", "Reverse Wall", "The whole wall swelling backwards for one bar, locked to the tempo, brighter and louder to the last instant, then gone into silence. Hold one note a bar before the drop; it swells and stops by itself. M1 tone, M2 fuzz, M3 a tail after the cut, M4 space.")
            .wave (A, "Fuzz Stack", 0.6f, 0.5f).unison (A, 4, 0.14f, 0.6f, 0.9f)
            .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, 0, 0, 7.0f)
            .wave (C, "Sine", 0.0f, 0.35f).tune (C, -1)
            .noise (NoiseType::Pink, 0.15f, 0.0f)
            .filter (0, FT::LP24, 600.0f, 0.15f, 0.2f, 0.3f)
            .env (0, 0.002f, 0.1f, 1.0f, 0.03f)
            .amp (0.0f)
            .lfo (1, [] { LfoShape l; l.add (0.0f, 0.0f, 0.6f); l.add (0.985f, 1.0f); l.add (1.0f, 0.0f); return l; }(), Bar1, LfoMode::OneShot)
            .modUni (M::Lfo2, pid::AmpLevel, 1.0f).modUni (M::Lfo2, cut (0), oct (3.5f))
            .dist (DistType::HardClip, 0.35f, 0.6f, 0.5f)
            .hyper (0.4f, 0.35f, 5, 0.3f, 0.35f)
            .tape (0.05f, 0.04f, 0.4f, 0.0f, 0.3f)
            .stereo (1.15f, 200.0f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "FUZZ").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pos (A), 0.2f).mod (M::Macro2, pid::StereoOut, -0.13f)
            .macro (2, "TAIL").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, pid::TapeWow, 0.2f);
        washOnM4 (s, 0.3f).tags ({ "cinematic", "experimental", "dirty", "wide", "wavetable" });
    }

    // =========================================================================================
    // Sequence: speak within 20 ms, stop within 1.5 s; rhythm over the held notes, no tune
    // =========================================================================================
    {
        auto& s = b.add ("Sequence", "Tremolo Pulse", "A fuzz chord pulsing through a square tremolo in dotted eighths, locked to the tempo, so a held chord plays a syncopated rhythm: the Fuzz Stack wave and a saw over a triangle an octave down. Hold chords for a bar or two; the pulse starts with the song and stops a fifth of a second after you let go. M1 tone, M2 how hard it chops, M3 length, M4 space; hard notes are brighter.")
            .wave (A, "Fuzz Stack", 0.45f, 0.5f)
            .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, 0, 0, 7.0f)
            .wave (C, "Triangle", 0.0f, 0.4f).tune (C, -1)
            .filter (0, FT::LP24, 2600.0f, 0.15f, 0.1f, 0.35f)
            .env (1, 0.0f, 1.5f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
            .env (0, 0.002f, 0.5f, 0.9f, 0.2f)
            .voices (8)
            .dist (DistType::HardClip, 0.25f, 0.5f, 0.45f)
            .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.25f)
            .tremolo (EighthD, 0.9f, 1.0f, 0.0f)
            .eq (1.0f, -2.0f, -2.0f, 350.0f, 120.0f, 6000.0f, 0.9f)
            .stereo (1.1f, 200.0f)
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Velocity, pos (A), 0.15f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "CHOP").mod (M::Macro2, pid::TremDepth, 0.1f).mod (M::Macro2, pid::TremShape, -0.6f);
        lengthOnM3 (s, 0.1f, 0.12f);
        washOnM4 (s, 0.3f, 1.8f).tags ({ "experimental", "hip-hop", "rhythmic", "dirty", "wavetable", "velocity" });
    }

    {
        auto& s = b.add ("Sequence", "Delay Cascade", "Each note multiplied into a tight burst of sixteenths: a short fuzz note, an echo in sixteenths, then grains locked to the same sixteenths that scatter the echoes into a cascade. Play single notes or sparse chords and let the burst answer; it stops about a second after you let go. M1 tone, M2 how long the burst runs, M3 length, M4 space; hard notes are brighter.")
            .wave (A, "Fuzz Stack", 0.5f, 0.55f)
            .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
            .filter (0, FT::LP24, 1800.0f, 0.4f, 0.1f, 0.35f)
            .env (1, 0.0f, 0.15f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (1.5f))
            .env (0, 0.001f, 0.18f, 0.25f, 0.12f)
            .voices (8)
            .dist (DistType::HardClip, 0.25f, 0.5f, 0.45f)
            .delay (Sixteenth, 0.35f, 0.3f, DelayMode::PingPong)
            .grains (125.0f, 60.0f, 16.0f, 0.0f, 0.2f, 0.2f, 0.35f)
            .set (pid::GrainSync, 1.0f).set (pid::GrainDiv, (float) Sixteenth)
            .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.25f)
            .stereo (1.1f, 200.0f)
            .fxFirst ({ Fx::Distortion, Fx::Tape, Fx::Delay, Fx::Grains })
            .mod (M::Velocity, cut (0), oct (0.8f))
            .mod (M::Velocity, pos (A), 0.15f)
            .drift (0)
            .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
            .macro (1, "BURST").mod (M::Macro2, pid::DelayFb, 0.15f).mod (M::Macro2, pid::GrainFb, 0.2f);
        lengthOnM3 (s, 0.1f, 0.12f);
        washOnM4 (s, 0.3f, 1.8f).tags ({ "experimental", "hip-hop", "rhythmic", "glitchy", "wavetable", "velocity" });
    }
}

} // namespace cnoidal::bank
