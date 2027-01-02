// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Resonant Bodies", pack 17 of docs/presets-500-plan.md: objects and materials
// struck, plucked, rubbed and blown (plates, tubes, glass, springs, wire, clay, cardboard; never
// instruments), for sound sculpture, installations and the odd sound in a beat. Like every pack
// after the plan, each sound is held to the solid, polished and novelty checks as well as the
// style guide.
//
// What makes a body here: the engine's resonant parts, which the bank had hardly played. The
// Resonator rings the newest key in a chord of four tuned strings; Comb + rings every harmonic of
// its note and Comb - only the odd ones, an octave down (a closed tube); Peak lifts one band (a
// box's thump); Morph moves from low-pass through band-pass to high-pass (a skin). Each is excited
// by an impulse, a burst of noise, a click train or a rub. Two pieces of material are made for the
// pack: the Plate Modes table (a square plate's modes over a soft body) and the Spring Tank sample
// (a struck spring tank's boing and drip).
//
// A struck object is easily tinny, so every one has a body under its ring: a low mode an octave
// down, a thump at the strike, or a fuller excitation, warmed by tape, with a soft top. Bells and
// plucks still speak at once; pads speak within 60 ms and hold; basses stop within a quarter
// second. M1 tone, M2 character, M3 time, M4 space (on the bass, KNOCK), with M3 and M4 dry or
// short at zero.
//
// Combs sit in Filter 2 wherever they can: drift() moves Filter 1's cutoff by up to a fifth of an
// octave, which on a comb is its pitch. Where Filter 1 is a comb too, ringDrift() below gives it a
// few cents instead.
//
// The Tube Air table (made by pack 18, Body & Voice) is meant for the tube sounds; until the packs
// meet, Hollow Tube stands in with the Odd Bloom table and Whirled Tube with Overtone Singer.
//
// The brief, one line per sound:
//   Pluck    Glass Rod (a high-Q comb, very pure, with the rod's second mode at 2.76 times),
//            Spring Coil (a comb falling fast into the note, the boing, over the Spring Tank
//            sample), Tense Wire (two bright combs a few cents apart, beating, damped on release),
//            Hollow Tube (a key-tracked Comb -, quick), Ceramic Pluck (Plate Modes high and short
//            over a knock), Ruler Twang (a buzz whose pitch rises as it shortens)
//   Drums    Clay Pot (a low Comb - and a short body), Cardboard Box (noise through a Peak at
//            180 Hz over a thump), Taut Membrane (noise through a Morph filter sweeping down, a
//            skin's first two modes), Metal Bin (the Bowed Metal sample's attack into the Resonator)
//   Bells    Steel Plate (Plate Modes struck into the Resonator's fifths and a Peak), Water Glass
//            (near-sines beating slowly, a tap), Brake Drum (the Ring Metal table into the
//            Resonator's octaves)
//   Texture  Rain on Tin (random clicks into a comb that jumps in pitch, and the Resonator),
//            Creaking Door (a click train through a comb an LFO sweeps, with friction noise),
//            Aeolian Wire (noise through a band that jumps between a high-Q comb's harmonics),
//            Simmer (granular Bubbles into the Resonator)
//   Pad      Resonant Room (noise ringing a comb on every note of the chord), Rubbed Rim (friction
//            noise into a high comb, wavering), Pulsing Plate (Plate Modes pulsing under slow noise)
//   Lead     Bottle Blow (a sine and breath through a band on the note), Whirled Tube (the mod
//            wheel spins the tube: the Overtone Singer table's narrow peak jumps up its harmonics)
//   FX       Snapping Cable (a snap and the Spring Tank's long dispersion), Dropped Tray (Resonator
//            hits speeding up as it spins to rest)
//   Bass     Tank Bass (a driven sine and a sub under a low Comb - that rings for a quarter second)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    constexpr float kC4 = 261.63f;          // a key-tracked filter's cutoff at note 60: tuned to the note played

    // drift() for a sound whose Filter 1 is a comb: the same slow wander on A and B (those that are
    // on), and a few cents on the comb's pitch (its cutoff), where drift() would move a filter a
    // fifth of an octave.
    Sound& ringDrift (Sound& s, int index)
    {
        const int source = M::Lfo1 + index;
        s.lfoHz (index, LfoShape::sine(), 0.22f, LfoMode::Trigger).lfoRandom (index, true);
        if (s.p.values[oscParam (A, OscP::On)] >= 0.5f)
            s.modBi (source, fine (A), ct (2.4f));
        if (s.p.values[oscParam (B, OscP::On)] >= 0.5f)
            s.modBi (source, fine (B), -ct (2.0f));
        return s.modBi (source, cut (0), oct (3.0f / 1200.0f)).modBi (M::Random, cut (0), oct (2.0f / 1200.0f));
    }
}

void addResonantBodies (Bank& b)
{
    b.pack ("Resonant Bodies");

    // =========================================================================================
    // Pluck: speak within 10 ms, stop within 1.2 s
    // =========================================================================================
    b.add ("Pluck", "Glass Rod", "A struck glass rod for R&B and hip-hop melodies: a pure, high-Q comb ringing on the note, the rod's glassy second mode fading above it, over a round sine an octave below. Play single notes and open fifths in the middle and top of the keyboard; it speaks at once and stops a third of a second after you let go. M1 tone, M2 glass, M3 length, M4 space; hard notes strike brighter, and the mod wheel adds vibrato.")
        .noise (NoiseType::White, 0.0f, 0.2f, false, 0.4f)
        .env (2, 0.0f, 0.008f, 0.0f, 0.008f).modUni (M::Env3, pid::NoiseLevel, 0.88f, M::Velocity)
        .filter (1, FT::CombPlus, kC4, 0.985f, 0.0f, 1.0f).morph (1, 0.45f)
        .wave (A, "Sine", 0.0f, 0.0f).tune (A, 1, 5, 57.0f).direct (A)
        .env (3, 0.0f, 0.5f, 0.0f, 0.3f).mod (M::Env4, level (A), 0.45f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1).direct (B)
        .wave (C, "Sine", 0.0f, 0.3f).direct (C)
        .env (0, 0.001f, 2.2f, 0.0f, 0.32f)
        .voices (12)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .reverb (0.08f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6500.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (1), -0.2f)
        .wheelVibrato (10.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.35f)
        .macro (1, "GLASS").mod (M::Macro2, level (A), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "glassy", "clean", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Spring Coil", "A plucked spring for hip-hop and experimental beats: a comb that falls fast into the note, the boing, over the Spring Tank's drip and a soft sine an octave below. Play short notes and let some ring into the next; it stops a third of a second after you let go. M1 tone, M2 boing, M3 length, M4 space; hard notes boing wider and brighter, and the mod wheel adds more of the spring.")
        .sample (A, "Spring Tank", 0.45f)
        .noise (NoiseType::White, 0.0f, 0.0f, false, 0.4f)
        .env (2, 0.0f, 0.01f, 0.0f, 0.01f).modUni (M::Env3, pid::NoiseLevel, 0.88f, M::Velocity)
        .filter (1, FT::CombPlus, kC4, 0.95f, 0.0f, 1.0f).morph (1, 0.3f)
        .env (1, 0.0f, 0.09f, 0.0f, 0.09f).mod (M::Env2, cut (1), oct (1.25f), M::Velocity)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1).direct (B)
        .mod (M::Env2, pitch (B), st (7.0f))
        .wave (C, "Sine", 0.0f, 0.3f).direct (C)
        .env (0, 0.001f, 1.3f, 0.0f, 0.3f)
        .voices (10)
        .tape (0.02f, 0.0f, 0.35f, 0.0f, 0.25f)
        .reverb (0.08f, 1.3f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (1), -0.15f)
        .mod (M::ModWheel, level (A), 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.3f)
        .macro (1, "BOING").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f).mod (M::Macro2, level (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "experimental", "plucky", "metallic", "organic", "sample", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Tense Wire", "A plucked fence wire for trap and experimental beats: two bright comb rings a few cents apart that beat against each other, over a sine an octave below, damped the moment you let go. Hold notes to let the wire ring and beat; lift them to choke it. M1 tone, M2 beat, M3 length, M4 space; hard notes pluck brighter, and the mod wheel darkens it.")
        .off (A)
        .noise (NoiseType::White, 0.0f, 0.1f, false, 0.4f)
        .env (2, 0.0f, 0.006f, 0.0f, 0.006f).modUni (M::Env3, pid::NoiseLevel, 0.88f, M::Velocity)
        .set (pid::NoiseFilterBal, 0.5f)
        .filter (0, FT::CombPlus, kC4, 0.993f, 0.0f, 1.0f).morph (0, 0.2f)
        .filter (1, FT::CombPlus, kC4 * 1.0076f, 0.99f, 0.0f, 1.0f).morph (1, 0.25f)
        .parallel()
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1).direct (B)
        .wave (C, "Triangle", 0.0f, 0.25f).direct (C)
        .env (0, 0.001f, 3.0f, 0.0f, 0.1f)
        .voices (10)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.3f)
        .eq (0.0f, 0.0f, -4.0f, 1000.0f, 120.0f, 6000.0f)
        .reverb (0.07f, 1.3f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (0), -0.15f).mod (M::Velocity, morphOf (1), -0.15f)
        .mod (M::ModWheel, morphOf (0), 0.3f).mod (M::ModWheel, morphOf (1), 0.3f);
    ringDrift (b.sounds.back(), 0)
        .macro (0, "TONE").mod (M::Macro1, morphOf (0), -0.2f).mod (M::Macro1, morphOf (1), -0.2f)
        .macro (1, "BEAT").mod (M::Macro2, cut (1), oct (0.02f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "trap", "experimental", "metallic", "bright", "plucky", "parallel-filter", "velocity", "mod-wheel" });

    b.add ("Pluck", "Hollow Tube", "A struck hollow tube for hip-hop and R&B: a quick, woody knock through a key-tracked Comb -, which rings only the odd harmonics, as a tube closed at one end does, over a sine on the note. Play short, rhythmic lines; it dies in about half a second and stops a fifth of a second after you let go. M1 tone, M2 hollow, M3 length, M4 space; hard notes knock harder and brighter, and the mod wheel opens the tube.")
        .wave (A, "Odd Bloom", 0.25f, 0.55f)
        .env (1, 0.0f, 0.06f, 0.0f, 0.06f).mod (M::Env2, level (A), 0.35f)
        .noise (NoiseType::Pink, 0.0f, 0.0f, false, 0.3f)
        .env (2, 0.0f, 0.01f, 0.0f, 0.01f).modUni (M::Env3, pid::NoiseLevel, 0.75f, M::Velocity)
        .filter (1, FT::CombMinus, 2.0f * kC4, 0.9f, 0.0f, 1.0f).morph (1, 0.3f)
        .wave (B, "Sine", 0.0f, 0.5f).direct (B)
        .wave (C, "Sine", 0.0f, 0.3f).tune (C, -1).direct (C)
        .env (0, 0.001f, 0.6f, 0.0f, 0.2f)
        .voices (10)
        .dist (DistType::Tube, 0.25f, 0.4f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.25f)
        .reverb (0.07f, 1.0f, 0.4f, 0.6f).reverbTone (250.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (1), -0.2f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.3f).mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "HOLLOW").mod (M::Macro2, reso (1), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "r&b", "hollow", "organic", "percussive", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Ceramic Pluck", "A plucked ceramic tab for trap and R&B melodies: a high, short, inharmonic ring from the Plate Modes table over a sine on the note and a soft knock an octave below, so it taps clean without going thin. Play quick single notes high up; it is gone in under half a second. M1 tone, M2 ceramic, M3 length, M4 space; hard notes strike brighter, and the mod wheel softens the strike.")
        .wave (A, "Plate Modes", 0.5f, 0.5f).tune (A, 1)
        .env (1, 0.0f, 0.15f, 0.0f, 0.15f).mod (M::Env2, pos (A), 0.25f)
        .wave (B, "Sine", 0.0f, 0.6f).direct (B)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1).direct (C)
        .env (3, 0.0f, 0.012f, 0.0f, 0.012f).mod (M::Env4, pitch (C), st (12.0f))
        .filter (0, FT::LP12, 2800.0f, 0.1f, 0.0f, 0.5f)
        .filter (1, FT::Peak, 1200.0f, 0.45f, 0.0f, 0.5f).morph (1, 0.25f)
        .env (0, 0.001f, 0.5f, 0.0f, 0.18f)
        .voices (12)
        .dist (DistType::Tube, 0.3f, 0.4f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .reverb (0.08f, 1.0f, 0.4f, 0.6f).reverbTone (250.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), -oct (1.5f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "CERAMIC").mod (M::Macro2, pos (A), 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "trap", "r&b", "glassy", "short", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Ruler Twang", "A ruler twanged over the edge of a desk, for hip-hop and experimental beats: a buzzing, woody tone whose pitch rises into the note as the ruler shortens, over a triangle an octave below. Play short notes and let the rise land on the beat; it stops a quarter second after you let go. M1 tone, M2 rise, M3 length, M4 space; hard notes buzz harder and rise further, and the mod wheel adds a wobble.")
        .wave (A, "Pulse Width", 0.25f, 0.55f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1).direct (B)
        .wave (C, "Sine", 0.0f, 0.3f).direct (C)
        .env (1, 0.0f, 0.5f, 0.0f, 0.5f).envShape (1, 0.0f, 0.3f, 0.0f)
        .mod (M::Env2, pitch (A), -st (5.0f)).mod (M::Env2, pitch (B), -st (5.0f)).mod (M::Env2, pitch (C), -st (5.0f))
        .filter (0, FT::LP24, 1400.0f, 0.3f, 0.2f, 0.6f)
        .env (2, 0.0f, 0.35f, 0.0f, 0.3f).mod (M::Env3, cut (0), oct (1.2f))
        .lfoHz (1, LfoShape::triangle(), 7.0f, LfoMode::Trigger)
        .modBi (M::Lfo2, fine (A), ct (14.0f), M::ModWheel)
        .env (0, 0.001f, 1.0f, 0.0f, 0.25f)
        .voices (10)
        .dist (DistType::Tube, 0.25f, 0.5f, 0.6f)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.25f)
        .reverb (0.07f, 1.0f, 0.4f, 0.6f).reverbTone (250.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.1f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "RISE").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "experimental", "organic", "gritty", "plucky", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Drums: played from soft to hard; no solid limits
    // =========================================================================================
    b.add ("Drums", "Clay Pot", "A hollow clay pot struck with the flat of the hand, for hip-hop and afro grooves: a low, round thump through a Comb -, which rings the pot's odd modes, with a short body. It follows the keyboard, so play it on a few keys for a set of pots. M1 tone, M2 hollow, M3 length, M4 space; hard hits slap brighter.")
        .wave (A, "Sine", 0.0f, 0.8f).tune (A, -1).direct (A).phase (A, 0.0f, 0.0f)
        .env (1, 0.0f, 0.03f, 0.0f, 0.03f).mod (M::Env2, pitch (A), st (7.0f))
        .noise (NoiseType::Pink, 0.0f, 0.0f, false, 0.2f)
        .env (2, 0.0f, 0.015f, 0.0f, 0.015f).modUni (M::Env3, pid::NoiseLevel, 0.94f, M::Velocity)
        .wave (B, "Odd Bloom", 0.1f, 0.0f).tune (B, -1)
        .mod (M::Env3, level (B), 0.45f)
        .filter (1, FT::CombMinus, kC4, 0.85f, 0.0f, 1.0f).morph (1, 0.35f)
        .env (0, 0.001f, 0.6f, 0.0f, 0.3f)
        .voices (8)
        .transient (0.4f, 0.2f)
        .dist (DistType::Tube, 0.2f, 0.4f, 0.5f)
        .tape (0.0f, 0.0f, 0.4f, 0.0f, 0.25f)
        .reverb (0.06f, 0.8f, 0.35f, 0.6f).reverbTone (250.0f, 6000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (1), -0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.3f)
        .macro (1, "HOLLOW").mod (M::Macro2, reso (1), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.05f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "afro", "organic", "hollow", "percussive", "wavetable", "velocity" });

    b.add ("Drums", "Cardboard Box", "A dull cardboard box hit with a fist, for lo-fi and boom-bap beats: noise through a Peak filter at 180 Hz over a short, round thump, with the top rolled off. Play it as a soft low hit under a beat, or on the backbeat where a crack would be too much. M1 tone, M2 box, M3 length, M4 space; hard hits thump harder.")
        .noise (NoiseType::Pink, 0.0f, -0.3f, false, 0.2f)
        .env (2, 0.0f, 0.12f, 0.0f, 0.12f).modUni (M::Env3, pid::NoiseLevel, 1.0f, M::Velocity)
        .filter (0, FT::LP12, 1100.0f, 0.1f)
        .filter (1, FT::Peak, 180.0f, 0.7f).morph (1, 0.0f)
        .wave (A, "Sine", 0.0f, 0.75f).tune (A, -2, 7).fixedPitch (A).direct (A).phase (A, 0.0f, 0.0f)
        .env (1, 0.0f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (10.0f))
        .env (0, 0.001f, 0.45f, 0.0f, 0.2f)
        .voices (8)
        .transient (-0.2f, 0.5f)
        .dist (DistType::Tube, 0.4f, 0.7f, 0.5f)
        .tape (0.0f, 0.0f, 0.4f, 0.0f, 0.3f)
        .reverb (0.05f, 0.7f, 0.3f, 0.6f).reverbTone (250.0f, 5000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BOX").mod (M::Macro2, morphOf (1), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.03f).mod (M::Macro3, envP (2, EnvP::Decay), 0.015f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.15f)
        .tags ({ "lo-fi", "hip-hop", "dark", "organic", "percussive", "wavetable", "velocity" });

    b.add ("Drums", "Taut Membrane", "A stretched skin struck near its edge, for hip-hop and afro grooves: a burst of noise through a Morph filter that sweeps down from bright to low, over the skin's first two modes, which drop a little in pitch. It follows the keyboard, so play it on a few keys for a set of skins. M1 tone, M2 skin, M3 length, M4 space; hard hits snap brighter.")
        .noise (NoiseType::White, 0.0f, 0.0f, false, 0.3f)
        .env (2, 0.0f, 0.045f, 0.0f, 0.045f).modUni (M::Env3, pid::NoiseLevel, 0.94f, M::Velocity)
        .filter (0, FT::Morph24, 200.0f, 0.45f).morph (0, 0.45f)
        .env (1, 0.0f, 0.09f, 0.0f, 0.09f).mod (M::Env2, cut (0), oct (3.5f)).mod (M::Env2, morphOf (0), 0.3f)
        .wave (A, "Sine", 0.0f, 0.75f).tune (A, -1).direct (A).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, -1, 8).direct (B).phase (B, 0.0f, 0.0f)
        .env (3, 0.0f, 0.05f, 0.0f, 0.05f).mod (M::Env4, pitch (A), st (4.0f)).mod (M::Env4, pitch (B), st (4.0f))
        .env (0, 0.001f, 0.6f, 0.0f, 0.3f)
        .voices (8)
        .transient (0.35f, 0.2f)
        .dist (DistType::Tube, 0.25f, 0.4f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.25f)
        .reverb (0.06f, 0.8f, 0.35f, 0.6f).reverbTone (250.0f, 6000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SKIN").mod (M::Macro2, level (B), 0.22f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.05f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "afro", "organic", "punchy", "percussive", "wavetable", "velocity" });

    b.add ("Drums", "Metal Bin", "A metal rubbish bin struck with a stick, for industrial and hip-hop beats: the Bowed Metal sample's attack and a thump ringing the Resonator, whose tuned strings follow the key in a minor chord. Play it on the backbeat or as a fill, on a few keys for bins of different sizes. M1 tone, M2 ring, M3 length, M4 space; hard hits clang harder.")
        .sample (A, "Bowed Metal", 0.0f)
        .env (1, 0.0f, 0.5f, 0.0f, 0.3f).envShape (1, 0.0f, 0.2f, -0.45f).mod (M::Env2, level (A), 0.95f, M::Velocity)
        .noise (NoiseType::White, 0.0f, 0.0f, false, 0.3f)
        .env (2, 0.0f, 0.012f, 0.0f, 0.012f).modUni (M::Env3, pid::NoiseLevel, 1.0f, M::Velocity)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -1).direct (B).phase (B, 0.0f, 0.0f)
        .mod (M::Env2, level (B), 0.9f)
        .env (3, 0.0f, 0.04f, 0.0f, 0.04f).mod (M::Env4, pitch (B), st (7.0f))
        .filter (0, FT::HP12, 100.0f, 0.1f)
        .env (0, 0.001f, 1.1f, 0.0f, 0.35f)
        .voices (6)
        .transient (-0.2f, 0.5f)
        .dist (DistType::Tube, 0.45f, 0.7f, 0.5f)
        .tape (0.0f, 0.0f, 0.4f, 0.0f, 0.25f)
        .resonator (ResoChord::Minor, 0.9f, 0.6f, 0.45f)
        .reverb (0.06f, 0.9f, 0.4f, 0.6f).reverbTone (250.0f, 6000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, pid::ResoBright, 0.35f)
        .macro (1, "RING").mod (M::Macro2, pid::ResoDecay, 0.12f).mod (M::Macro2, pid::ResoMix, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::ResoDecay, 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "hip-hop", "metallic", "gritty", "percussive", "sample", "wavetable", "velocity" });

    // =========================================================================================
    // Bells: speak within 10 ms, stop within 2.5 s
    // =========================================================================================
    b.add ("Bells", "Steel Plate", "A large, thin steel plate struck with a soft beater, for cinematic and experimental hip-hop: the Plate Modes table's inharmonic ring over the plate's low mode an octave below, ringing on in the Resonator's fifths through a Peak filter. Play slow single notes and let each ring about two seconds. M1 tone, M2 plate, M3 length, M4 space; hard notes strike brighter, and the mod wheel adds a slow wobble.")
        .wave (A, "Plate Modes", 0.55f, 0.45f)
        .env (1, 0.0f, 0.6f, 0.0f, 0.5f).mod (M::Env2, pos (A), 0.35f)
        .env (3, 0.0f, 0.3f, 0.0f, 0.3f).mod (M::Env4, level (A), 0.3f)
        .noise (NoiseType::White, 0.0f, 0.0f, false, 0.3f)
        .env (2, 0.0f, 0.008f, 0.0f, 0.008f).modUni (M::Env3, pid::NoiseLevel, 0.62f, M::Velocity)
        .filter (0, FT::Peak, 700.0f, 0.4f, 0.0f, 0.5f).morph (0, 0.2f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1).direct (B)
        .wave (C, "Sine", 0.0f, 0.25f).direct (C)
        .env (0, 0.001f, 2.2f, 0.0f, 0.4f)
        .voices (8)
        .transient (0.3f, 0.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .resonator (ResoChord::Fifth, 1.7f, 0.55f, 0.3f)
        .reverb (0.08f, 1.5f, 0.6f, 0.6f).reverbTone (250.0f, 6500.0f, 35.0f)
        .stereo (1.0f, 200.0f)
        .lfoHz (2, LfoShape::sine(), 0.6f, LfoMode::Trigger)
        .modBi (M::Lfo3, pos (A), 0.12f, M::ModWheel)
        .mod (M::Velocity, pos (A), 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, pos (A), 0.3f).mod (M::Macro1, pid::ResoBright, 0.25f)
        .macro (1, "PLATE").mod (M::Macro2, pid::ResoMix, 0.18f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::ResoDecay, 0.08f).mod (M::Macro3, envP (0, EnvP::Decay), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "cinematic", "hip-hop", "metallic", "deep", "long", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Water Glass", "A glass of water struck with a spoon, for R&B and lo-fi melodies: two near-sines a few cents apart beating slowly, a glassy partial above that fades first, and the soft knock of the tap. Play single notes and thirds; the beating wanders a little, as the water moves. M1 tone, M2 beat, M3 length, M4 space; hard notes tap brighter, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, 0, 0, 3.5f)
        .wave (C, "Sine", 0.0f, 0.1f).tune (C, 1, 5, 20.0f)
        .env (1, 0.0f, 0.9f, 0.0f, 0.5f).mod (M::Env2, level (C), 0.25f)
        .sub (SubShape::Sine, -1, 0.0f, true)
        .env (3, 0.0f, 0.1f, 0.0f, 0.1f).modUni (M::Env4, pid::SubLevel, 0.55f)
        .noise (NoiseType::Pink, 0.0f, 0.2f, false, 0.3f)
        .env (2, 0.0f, 0.006f, 0.0f, 0.006f).modUni (M::Env3, pid::NoiseLevel, 0.44f, M::Velocity)
        .filter (0, FT::BP12, 1800.0f, 0.3f, 0.0f, 0.5f)
        .direct (A).direct (B).direct (C)
        .lfoHz (1, LfoShape::sine(), 0.35f, LfoMode::Trigger)
        .modBi (M::Lfo2, fine (B), ct (1.5f))
        .env (0, 0.001f, 2.4f, 0.0f, 0.45f)
        .voices (10)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .reverb (0.08f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6500.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, level (C), 0.12f)
        .wheelVibrato (10.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, level (C), 0.25f)
        .macro (1, "BEAT").mod (M::Macro2, fine (B), ct (5.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "lo-fi", "glassy", "soft", "clean", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Brake Drum", "A car's brake drum struck with a hammer, for industrial and dark hip-hop: the Ring Metal table's clang over a low sine, ringing on in the Resonator's octaves, with a little grit. Play single notes low in the keyboard for a heavy, iron ring. M1 tone, M2 clang, M3 length, M4 space; hard notes strike harder and brighter, and the mod wheel darkens it.")
        .wave (A, "Ring Metal", 0.35f, 0.55f)
        .env (1, 0.0f, 0.5f, 0.0f, 0.4f).mod (M::Env2, pos (A), 0.3f)
        .noise (NoiseType::White, 0.0f, 0.0f, false, 0.3f)
        .env (2, 0.0f, 0.01f, 0.0f, 0.01f).modUni (M::Env3, pid::NoiseLevel, 0.69f, M::Velocity)
        .filter (0, FT::LP12, 4500.0f, 0.1f, 0.0f, 0.3f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1).direct (B)
        .wave (C, "Triangle", 0.0f, 0.2f).direct (C)
        .env (0, 0.001f, 1.8f, 0.0f, 0.4f)
        .voices (8)
        .dist (DistType::Tube, 0.2f, 0.4f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.25f)
        .resonator (ResoChord::Octave, 1.5f, 0.45f, 0.4f)
        .reverb (0.07f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, cut (0), -oct (1.5f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, pid::ResoBright, 0.25f)
        .macro (1, "CLANG").mod (M::Macro2, pos (A), 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::ResoDecay, 0.08f).mod (M::Macro3, envP (0, EnvP::Decay), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "hip-hop", "metallic", "dark", "gritty", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Texture: speak within 150 ms, hold, stop within 2.5 s
    // =========================================================================================
    b.add ("Texture", "Rain on Tin", "Rain on a tin roof, for lo-fi and ambient beds: random clicks through a comb that jumps to a new pitch with every drop, the roof ringing in the Resonator's chord on the key, over a low hum. Hold a chord under a beat or a vocal; it stops soon after you let go. M1 tone, M2 drops, M3 ring, M4 space.")
        .noise (NoiseType::Crackle, 1.0f, 0.0f, false, 0.6f)
        .filter (1, FT::CombPlus, 1400.0f, 0.92f, 0.0f, 0.5f).morph (1, 0.35f)
        .lfoHz (0, LfoShape::sine(), 9.0f, LfoMode::Free).lfoRandom (0, false)
        .modBi (M::Lfo1, cut (1), oct (1.2f))
        .wave (A, "Triangle", 0.0f, 0.4f).tune (A, -1).direct (A)
        .wave (B, "Plate Modes", 0.2f, 0.2f).direct (B)
        .env (0, 0.02f, 0.5f, 1.0f, 0.6f)
        .voices (8)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.3f)
        .resonator (ResoChord::Sus, 1.2f, 0.6f, 0.35f)
        .reverb (0.1f, 1.6f, 0.6f, 0.6f).reverbTone (300.0f, 6500.0f, 40.0f)
        .stereo (1.0f, 200.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.3f).mod (M::Macro1, pid::ResoBright, 0.2f)
        .macro (1, "DROPS").mod (M::Macro2, pid::NoiseLevel, 0.25f).mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "RING").mod (M::Macro3, pid::ResoDecay, 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "lo-fi", "ambient", "metallic", "organic", "noisy", "wavetable" });

    b.add ("Texture", "Creaking Door", "A slow creak of an old door, for cinematic and experimental beds: a train of clicks through a comb that a slow LFO sweeps up and down, with rough friction noise beside it and a low wooden hum under both. Hold single notes or a low chord; the creak drifts in pitch on its own. M1 tone, M2 creak, M3 sweep, M4 space.")
        .wave (A, "Impulse", 0.8f, 1.0f).tune (A, -2)
        .toFilter2 (A)
        .filter (1, FT::CombPlus, kC4, 0.9f, 0.0f, 1.0f).morph (1, 0.35f)
        .noise (NoiseType::Pink, 0.25f, 0.0f, false, 0.4f)
        .filter (0, FT::BP12, 1200.0f, 0.2f)
        .parallel()
        .lfoHz (0, LfoShape::triangle(), 0.22f, LfoMode::Trigger)
        .modBi (M::Lfo1, cut (1), oct (0.6f)).modBi (M::Lfo1, pitch (A), st (5.0f))
        .wave (B, "Triangle", 0.0f, 0.35f).tune (B, -1).direct (B)
        .env (0, 0.03f, 0.5f, 1.0f, 0.5f)
        .voices (6)
        .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.3f)
        .reverb (0.1f, 1.5f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 40.0f)
        .stereo (1.0f, 200.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.3f).mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "CREAK").mod (M::Macro2, reso (1), 0.08f).mod (M::Macro2, pid::NoiseLevel, 0.2f)
        .macro (2, "SWEEP").mod (M::Macro3, lfoRate (0), -rateX2)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "cinematic", "experimental", "organic", "eerie", "noisy", "parallel-filter", "wavetable" });

    b.add ("Texture", "Aeolian Wire", "Wind humming on a taut wire, for ambient and cinematic beds: noise through a band that jumps from one harmonic to another of a high-Q comb on the key, over a low hum, with the wind gusting. Hold single notes or open fifths; the harmonics move on their own. M1 tone, M2 wind, M3 jump rate, M4 space.")
        .noise (NoiseType::Pink, 0.75f, 0.0f, false, 0.5f)
        .filter (0, FT::BP24, 4.0f * kC4, 0.5f, 0.0f, 1.0f)
        .filter (1, FT::CombPlus, kC4, 0.985f, 0.0f, 1.0f).morph (1, 0.25f)
        .lfoHz (1, LfoShape::sine(), 0.9f, LfoMode::Trigger).lfoRandom (1, false).lfoSmooth (1, 0.3f)
        .modBi (M::Lfo2, cut (0), oct (1.2f))
        .lfoHz (2, LfoShape::sine(), 0.3f, LfoMode::Trigger).lfoRandom (2, true)
        .modBi (M::Lfo3, pid::NoiseLevel, 0.12f)
        .wave (A, "Sine", 0.0f, 0.4f).tune (A, -1).direct (A)
        .wave (B, "Triangle", 0.0f, 0.2f).direct (B)
        .env (0, 0.05f, 0.5f, 1.0f, 0.6f)
        .voices (6)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.3f)
        .reverb (0.1f, 1.6f, 0.6f, 0.6f).reverbTone (300.0f, 6500.0f, 40.0f)
        .stereo (1.0f, 200.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.25f)
        .macro (1, "WIND").mod (M::Macro2, pid::NoiseLevel, 0.2f).mod (M::Macro2, reso (0), -0.15f)
        .macro (2, "JUMPS").mod (M::Macro3, lfoRate (1), rateX2)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "ambient", "cinematic", "airy", "evolving", "noisy", "wavetable" });

    b.add ("Texture", "Simmer", "A pot of liquid simmering, for lo-fi and ambient beds: granular bubbles popping into the Resonator, which rings them in the key held, over a low, warm hum. Hold a note or a chord under a beat; the bubbles never repeat. M1 tone, M2 boil, M3 ring, M4 space.")
        .grain (A, "Bubbles", 0.3f, 0.08f, 28.0f, 0.75f).cloud (A, 0.6f, 0.1f, 0.5f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, -1).direct (B)
        .wave (C, "Triangle", 0.0f, 0.18f).direct (C)
        .filter (0, FT::LP12, 3500.0f, 0.1f)
        .env (0, 0.03f, 0.5f, 1.0f, 0.5f)
        .voices (6)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.3f)
        .resonator (ResoChord::Octave, 0.6f, 0.5f, 0.35f)
        .reverb (0.1f, 1.5f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 40.0f)
        .stereo (1.0f, 200.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f)).mod (M::Macro1, pid::ResoBright, 0.2f)
        .macro (1, "BOIL").mod (M::Macro2, oscParam (A, OscP::GrnDensity), 0.2f)
        .macro (2, "RING").mod (M::Macro3, pid::ResoDecay, 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "lo-fi", "ambient", "organic", "soft", "granular", "wavetable" });

    // =========================================================================================
    // Pad: speak within 60 ms, hold, stop within 1.5 s
    // =========================================================================================
    b.add ("Pad", "Resonant Room", "A room of resonances for R&B and ambient: noise ringing a comb on every note of the chord, so the room hums the harmony back, over a soft triangle an octave below and a sine on the note, breathing slowly. Hold chords; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 ring, M3 time, M4 space; hard notes and aftertouch ring brighter, and the mod wheel adds vibrato.")
        .noise (NoiseType::Pink, 0.6f, 0.0f, false, 1.0f)
        .filter (0, FT::LP24, 3200.0f, 0.1f)
        .filter (1, FT::CombPlus, kC4, 0.975f, 0.0f, 1.0f).morph (1, 0.4f)
        .lfoHz (1, LfoShape::sine(), 0.15f, LfoMode::Trigger)
        .modBi (M::Lfo2, morphOf (1), 0.15f)
        .wave (A, "Triangle", 0.0f, 0.45f).tune (A, -1).direct (A)
        .wave (B, "Sine", 0.0f, 0.35f).direct (B)
        .env (0, 0.01f, 0.5f, 1.0f, 0.45f)
        .voices (8)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.3f)
        .chorus (0.3f, 0.3f, 0.5f, 9.0f, 0.1f)
        .reverb (0.1f, 1.5f, 0.6f, 0.6f).reverbTone (250.0f, 6500.0f, 35.0f)
        .stereo (1.2f, 200.0f)
        .mod (M::Velocity, morphOf (1), -0.15f)
        .mod (M::Aftertouch, morphOf (1), -0.15f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, morphOf (1), -0.2f)
        .macro (1, "RING").mod (M::Macro2, reso (1), 0.02f).mod (M::Macro2, pid::NoiseLevel, 0.15f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Attack), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "ambient", "airy", "warm", "evolving", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Rubbed Rim", "A metal rim rubbed round and round, for ambient and slow R&B: friction noise catching and slipping into a high, ringing comb an octave up that wavers as the hand moves, with the rim's inharmonic partials and a sine and triangle underneath. Hold chords; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 friction, M3 time, M4 space; hard notes and aftertouch rub harder, and the mod wheel widens the waver.")
        .noise (NoiseType::White, 0.3f, 0.0f, false, 1.0f)
        .lfoHz (1, LfoShape::sine(), 38.0f, LfoMode::Free).lfoRandom (1, false)
        .modBi (M::Lfo2, pid::NoiseLevel, 0.2f)
        .filter (1, FT::CombPlus, 2.0f * kC4, 0.995f, 0.0f, 1.0f).morph (1, 0.55f)
        .lfoHz (2, LfoShape::sine(), 4.5f, LfoMode::Trigger)
        .modBi (M::Lfo3, cut (1), oct (6.0f / 1200.0f))
        .lfoHz (3, LfoShape::sine(), 3.1f, LfoMode::Trigger)
        .modBi (M::Lfo4, cut (1), oct (14.0f / 1200.0f), M::ModWheel)
        .wave (B, "Plate Modes", 0.2f, 0.4f).tune (B, 1).direct (B)
        .wave (A, "Sine", 0.0f, 0.5f).direct (A)
        .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1).direct (C)
        .env (0, 0.01f, 0.5f, 1.0f, 0.45f)
        .voices (8)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.3f)
        .chorus (0.25f, 0.35f, 0.5f, 8.0f, 0.1f)
        .eq (0.0f, 0.0f, -3.0f, 1000.0f, 120.0f, 6000.0f)
        .reverb (0.1f, 1.5f, 0.6f, 0.6f).reverbTone (250.0f, 6500.0f, 35.0f)
        .stereo (1.2f, 200.0f)
        .mod (M::Velocity, pid::NoiseLevel, 0.15f)
        .mod (M::Aftertouch, pid::NoiseLevel, 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.25f)
        .macro (1, "FRICTION").mod (M::Macro2, lfoRate (1), -rateX2).mod (M::Macro2, pid::NoiseLevel, 0.15f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Attack), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "ambient", "r&b", "metallic", "evolving", "eerie", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Pulsing Plate", "Plate resonances pulsing gently under slow noise, for ambient and cinematic R&B: two Plate Modes layers whose partials pulse within a few decibels, a soft breath of noise rising and falling over them, and a sine an octave below. Hold chords; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 pulse, M3 time, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Plate Modes", 0.35f, 0.55f).pan (A, -0.35f)
        .wave (B, "Plate Modes", 0.6f, 0.35f).tune (B, 0, 0, 6.0f).pan (B, 0.35f)
        .lfoHz (1, LfoShape::sine(), 0.5f, LfoMode::Trigger)
        .modBi (M::Lfo2, level (A), 0.07f).modBi (M::Lfo2, pos (B), 0.12f)
        .lfoHz (2, LfoShape::triangle(), 0.13f, LfoMode::Trigger)
        .modBi (M::Lfo3, pos (A), 0.15f)
        .noise (NoiseType::Pink, 0.12f, 0.0f, false, 0.5f)
        .filter (0, FT::LP12, 2400.0f, 0.1f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1).direct (C)
        .env (0, 0.005f, 0.5f, 1.0f, 0.45f)
        .voices (8)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.3f)
        .chorus (0.25f, 0.25f, 0.4f, 10.0f, 0.1f)
        .reverb (0.1f, 1.5f, 0.6f, 0.6f).reverbTone (250.0f, 6500.0f, 35.0f)
        .stereo (1.2f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, pos (A), 0.15f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, pos (A), 0.2f)
        .macro (1, "PULSE").mod (M::Macro2, lfoRate (1), rateX2)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Attack), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "ambient", "cinematic", "r&b", "metallic", "evolving", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Lead: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Lead", "Bottle Blow", "Breath blown across the neck of a bottle, for R&B and lo-fi lines: a sine on the note with breath through a band on the same note, over a soft triangle an octave below, gliding a little between overlapping notes. Play slow lines one note at a time; it stops a fifth of a second after you let go. M1 tone, M2 breath, M3 length, M4 space; hard notes and aftertouch blow harder, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.6f).direct (A)
        .noise (NoiseType::Pink, 0.45f, 0.0f, false, 0.3f)
        .filter (0, FT::BP12, kC4, 0.8f, 0.0f, 1.0f)
        .lfoHz (1, LfoShape::sine(), 0.5f, LfoMode::Trigger).lfoRandom (1, true)
        .modBi (M::Lfo2, pid::NoiseLevel, 0.1f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, -1).direct (B)
        .env (0, 0.012f, 0.3f, 0.85f, 0.2f)
        .mono (0.04f)
        .tape (0.02f, 0.01f, 0.3f, 0.0f, 0.3f)
        .reverb (0.08f, 1.3f, 0.5f, 0.6f).reverbTone (250.0f, 6500.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pid::NoiseLevel, 0.2f)
        .mod (M::Aftertouch, pid::NoiseLevel, 0.15f)
        .autoVibrato (8.0f, 5.0f, 0.4f, 0.5f)
        .wheelVibrato (15.0f, 5.5f)
        .macro (0, "TONE").mod (M::Macro1, reso (0), -0.2f)
        .macro (1, "BREATH").mod (M::Macro2, pid::NoiseLevel, 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f);
    ringDrift (b.sounds.back(), 0)
        .tags ({ "r&b", "lo-fi", "airy", "soft", "organic", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Lead", "Whirled Tube", "A corrugated tube whirled round overhead, for experimental hip-hop and R&B: the mod wheel is how fast it spins, and as it speeds up the tone jumps up the tube's harmonics, from the note to a third, a fifth, an octave and beyond, with breath in it and a sine an octave below. Play one note at a time and ride the wheel to jump it up, or on an MPE controller slide up the key. M1 tone, M2 breath, M3 length, M4 space; hard notes blow breathier, and aftertouch spins it a little faster.")
        .wave (A, "Overtone Singer", 0.0f, 0.6f).tune (A, -2)
        .mod (M::ModWheel, pos (A), 0.5f)
        .lfoHz (1, LfoShape::sine(), 0.8f, LfoMode::Trigger)
        .modBi (M::Lfo2, pos (A), 0.01f)
        .noise (NoiseType::Pink, 0.25f, 0.0f, false, 0.3f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1).direct (B)
        .env (0, 0.01f, 0.3f, 0.85f, 0.2f)
        .mono (0.03f)
        .tape (0.02f, 0.01f, 0.35f, 0.0f, 0.3f)
        .reverb (0.08f, 1.3f, 0.5f, 0.6f).reverbTone (250.0f, 6500.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pid::NoiseLevel, 0.15f)
        .mod (M::Aftertouch, pos (A), 0.08f)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, pos (A), 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "BREATH").mod (M::Macro2, pid::NoiseLevel, 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "experimental", "hip-hop", "airy", "hollow", "evolving", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel", "mpe" });

    // =========================================================================================
    // FX: one long note; no solid limits
    // =========================================================================================
    b.add ("FX", "Snapping Cable", "A steel cable snapping under load, for cinematic and experimental transitions: a hard snap and a low thump, then a long, metallic zing falling away through the Spring Tank's dispersion. Play one note for one snap; lower keys make a heavier cable. M1 tone, M2 zing, M3 length, M4 space.")
        .sample (A, "Spring Tank", 1.0f).tune (A, -1)
        .noise (NoiseType::White, 0.0f, 0.0f, false, 0.3f)
        .env (2, 0.0f, 0.006f, 0.0f, 0.006f).modUni (M::Env3, pid::NoiseLevel, 0.8f)
        .filter (1, FT::CombPlus, kC4, 0.97f, 0.0f, 1.0f).morph (1, 0.2f)
        .env (1, 0.0f, 0.45f, 0.0f, 0.45f).mod (M::Env2, cut (1), oct (2.0f))
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -1).direct (B).phase (B, 0.0f, 0.0f)
        .env (3, 0.0f, 0.15f, 0.0f, 0.15f).mod (M::Env4, level (B), 0.65f).mod (M::Env4, pitch (B), st (24.0f))
        .env (0, 0.001f, 3.0f, 0.0f, 1.0f)
        .voices (4)
        .transient (0.4f, 0.0f)
        .dist (DistType::Tube, 0.25f, 0.4f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.25f)
        .reverb (0.12f, 1.8f, 0.6f, 0.6f).reverbTone (250.0f, 6500.0f, 40.0f)
        .stereo (1.0f, 200.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, morphOf (1), -0.3f)
        .macro (1, "ZING").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f).mod (M::Macro2, reso (1), 0.02f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "cinematic", "experimental", "metallic", "aggressive", "sample", "wavetable" });

    b.add ("FX", "Dropped Tray", "A metal tray dropped on a hard floor and spinning to rest, for cinematic and experimental transitions: one heavy crash, then hits that come faster and faster as it settles, each ringing the Resonator. Play one long note; it spins down over about three seconds. M1 tone, M2 spin, M3 length, M4 space.")
        .wave (A, "Impulse", 1.0f, 0.95f).tune (A, -4, -5)
        .env (1, 2.6f, 0.0f, 1.0f, 0.5f).envShape (1, 0.4f, 0.0f, 0.0f)
        .mod (M::Env2, pitch (A), st (30.0f))
        .filter (1, FT::Peak, 2000.0f, 0.4f, 0.0f, 0.0f).morph (1, 0.2f)
        .noise (NoiseType::White, 0.0f, 0.0f, false, 0.3f)
        .env (2, 0.0f, 0.02f, 0.0f, 0.02f).modUni (M::Env3, pid::NoiseLevel, 0.8f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -1).direct (B).phase (B, 0.0f, 0.0f)
        .env (3, 0.0f, 0.2f, 0.0f, 0.2f).mod (M::Env4, level (B), 0.6f).mod (M::Env4, pitch (B), st (12.0f))
        .env (0, 0.001f, 3.2f, 0.0f, 0.8f).envShape (0, 0.0f, 0.2f, -0.45f)
        .voices (4)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.25f)
        .resonator (ResoChord::Minor, 0.7f, 0.65f, 0.6f)
        .reverb (0.12f, 1.8f, 0.6f, 0.6f).reverbTone (250.0f, 6500.0f, 40.0f)
        .stereo (1.0f, 200.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, pid::ResoBright, 0.3f)
        .macro (1, "SPIN").mod (M::Macro2, envP (1, EnvP::Attack), -0.14f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f).mod (M::Macro3, pid::ResoDecay, 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "cinematic", "experimental", "metallic", "rhythmic", "wavetable" });

    // =========================================================================================
    // Bass: speak within 10 ms, stop within 0.8 s; mono below 150 Hz, no reverb
    // =========================================================================================
    b.add ("Bass", "Tank Bass", "A bass with a water tank's short, low ring in it, for hip-hop and trap: a firm sine and a sub an octave below it, driven warm, under a low Comb - that rings the odd harmonics for a moment, with a knock at the front, gone a quarter second after you let go. Play short, punchy lines low on the keyboard. M1 tone, M2 ring, M3 length, M4 knock; hard notes ring brighter, and the mod wheel opens the filter.")
        .wave (A, "Sine", 0.0f, 0.75f).direct (A).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.25f, true)
        .wave (B, "Tri to Saw", 0.3f, 0.5f)
        .env (1, 0.0f, 0.25f, 0.0f, 0.2f).mod (M::Env2, level (B), 0.3f)
        .noise (NoiseType::Pink, 0.0f, 0.0f, false, 0.0f)
        .env (2, 0.0f, 0.01f, 0.0f, 0.01f).modUni (M::Env3, pid::NoiseLevel, 0.5f)
        .filter (0, FT::LP24, 900.0f, 0.2f, 0.0f, 0.5f)
        .filter (1, FT::CombMinus, 2.0f * kC4, 0.8f, 0.0f, 1.0f).morph (1, 0.5f)
        .env (0, 0.001f, 0.6f, 0.75f, 0.25f)
        .mono (0.0f)
        .transient (0.15f, 0.0f)
        .dist (DistType::Tube, 0.6f, 0.8f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.25f)
        .stereo (1.0f, 150.0f)
        .mod (M::Velocity, level (B), 0.15f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "RING").mod (M::Macro2, reso (1), 0.08f).mod (M::Macro2, envP (1, EnvP::Decay), 0.07f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.15f)
        .macro (3, "KNOCK").mod (M::Macro4, pid::TransAttack, 0.25f).mod (M::Macro4, envP (2, EnvP::Decay), 0.05f)
        .tags ({ "hip-hop", "trap", "deep", "punchy", "sub", "mono", "wavetable", "velocity", "mod-wheel" });
}

} // namespace cnoidal::bank
