// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory bank, part 2: Pad, Strings, Bells, Texture, Vocal.
#include "PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addSpaceSounds (Bank& b)
{
    // =========================================================================================
    // Pad
    // =========================================================================================
    b.add ("Pad", "Warm Analog", "A soft, warm, slowly breathing analog pad, simple and round, for R&B, lo-fi and synthwave chords. M1 cutoff, M2 detune, M3 chorus, M4 space.")
        .wave (A, "Analog Saw", 0.8f).unison (A, 2, 0.2f)
        .wave (B, "Analog Saw", 0.8f, 0.7f).tune (B, 0, 0, -8.0f)
        .wave (C, "Basic Shapes", 0.25f, 0.5f).tune (C, -1)
        .filter (0, FT::LP24, 700.0f, 0.12f, 0.1f, 0.35f)
        .env (1, 1.2f, 2.0f, 0.6f, 1.5f).mod (M::Env2, cut (0), oct (1.8f))
        .lfoHz (0, LfoShape::sine(), 0.12f, LfoMode::Free).mod (M::Lfo1, cut (0), oct (0.4f))
        .env (0, 0.5f, 1.0f, 0.9f, 1.8f)
        .chorus (0.4f, 0.4f, 0.5f).reverb (0.3f, 3.5f, 0.7f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "DETUNE").mod (M::Macro2, detuneOf (A), 0.3f).mod (M::Macro2, fine (B), -ct (14.0f))
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "synthwave", "r&b", "warm", "soft", "analog", "wavetable", "unison" });

    b.add ("Pad", "Evolving Tables", "An evolving pad of two wavetables drifting at different speeds, so it never quite repeats. The mod wheel pushes the scan. M1 scan, M2 dark, M3 echo, M4 space.")
        .wave (A, "Harmonic Sweep", 0.3f).unison (A, 3, 0.18f)
        .wave (B, "Spectral Tilt", 0.4f, 0.6f).tune (B, -1).unison (B, 2, 0.15f, 0.7f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.07f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.28f)
        .lfoHz (1, LfoShape::triangle(), 0.045f, LfoMode::Free).mod (M::Lfo2, pos (B), 0.3f)
        .mod (M::ModWheel, pos (A), 0.3f)
        .filter (0, FT::LP12, 6000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.9f, 1.0f, 1.0f, 2.5f)
        .chorus (0.3f).delay (Quarter, 0.35f, 0.15f).reverb (0.38f, 5.0f, 0.8f)
        .macro (0, "SCAN").mod (M::Macro1, pos (A), 0.3f).mod (M::Macro1, pos (B), 0.25f)
        .macro (1, "DARK").mod (M::Macro2, cut (0), -oct (3.0f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "experimental", "evolving", "digital", "mod-wheel", "wavetable", "unison" });

    b.add ("Pad", "Velvet", "A smooth, warm, velvety pad with a quiet layer of saws for definition, for R&B and neo-soul chords. M1 saws, M2 tone, M3 space.")
        .sample (A, "Warm Pad")
        .wave (B, "Analog Saw", 0.6f, 0.35f).unison (B, 3, 0.2f)
        .filter (0, FT::LP12, 1800.0f, 0.08f, 0.0f, 0.3f)
        .env (0, 0.7f, 1.0f, 1.0f, 2.0f)
        .chorus (0.3f).reverb (0.32f, 4.0f, 0.75f)
        .macro (0, "SAWS").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "hip-hop", "r&b", "warm", "soft", "lush", "smooth", "wavetable", "sample", "unison" });

    b.add ("Pad", "Glass Cathedral", "Glassy, shimmering sustained tones in a huge reverb, for ambient and cinematic swells. M1 glass, M2 echo, M3 space.")
        .sample (A, "Glass Pad")
        .wave (B, "Glass", 0.4f, 0.4f).tune (B, 1)
        .lfoHz (0, LfoShape::sine(), 0.1f, LfoMode::Free).mod (M::Lfo1, pos (B), 0.3f)
        .env (0, 0.6f, 1.0f, 1.0f, 3.0f)
        .delay (QuarterD, 0.4f, 0.18f).reverb (0.45f, 7.0f, 0.9f, 0.35f)
        .macro (0, "GLASS").mod (M::Macro1, level (B), 0.35f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "cinematic", "glassy", "lush", "long", "wavetable", "sample" });

    b.add ("Pad", "Shimmer Rise", "A bright, airy pad whose high sparkle blooms a few seconds into each chord, with octaves climbing up into its hall. M1 sparkle, M2 width, M3 space.")
        .sample (A, "Shimmer")
        .wave (B, "Shimmer", 0.2f, 0.5f)
        .env (1, 2.5f, 2.0f, 1.0f, 2.0f).mod (M::Env2, pos (B), 0.7f)
        .env (0, 1.0f, 1.0f, 1.0f, 3.5f)
        .hyper (0.25f, 0.3f, 4, 0.5f).pitchFx (12, 0.18f, 0.35f, 0.6f, 90.0f).reverb (0.5f, 9.0f, 0.95f, 0.3f)
        .macro (0, "SPARKLE").mod (M::Macro1, level (B), 0.2f).mod (M::Macro1, pid::ReverbHighCut, 0.2f).mod (M::Macro1, pid::PitchMix, 0.25f)
        .macro (1, "WIDTH").mod (M::Macro2, pid::HyperMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "bright", "evolving", "airy", "dreamy", "wavetable", "sample" });

    b.add ("Pad", "Deep Space", "A dark, slowly turning drone pad for the low end of a film score or space ambient. M1 opens it, M2 phaser, M3 space.")
        .sample (A, "Deep Drone")
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Fractal", 0.3f, 0.3f).unison (C, 2, 0.1f)
        .filter (0, FT::LP24, 600.0f, 0.2f, 0.0f, 0.2f)
        .lfoHz (0, LfoShape::sine(), 0.05f, LfoMode::Free).mod (M::Lfo1, cut (0), oct (1.0f)).mod (M::Lfo1, pos (C), 0.3f)
        .env (0, 1.5f, 1.0f, 1.0f, 4.0f)
        .phaser (0.3f, 0.08f, 0.6f, 500.0f).reverb (0.5f, 10.0f, 1.0f, 0.6f)
        .macro (0, "OPEN").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "PHASER").mod (M::Macro2, pid::PhaserMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "cinematic", "dark", "evolving", "deep", "wavetable", "sample", "unison" });

    b.add ("Pad", "PWM Drift", "A warm, vintage pad of two pulse waves whose widths move slowly, for synthwave and retro chords. M1 cutoff, M2 pulse depth, M3 chorus, M4 space.")
        .wave (A, "Pulse Width", 0.3f)
        .wave (B, "Pulse Width", 0.4f, 0.75f).tune (B, 0, 0, 10.0f)
        .sub (SubShape::Triangle, -1, 0.4f)
        .lfoHz (0, LfoShape::triangle(), 0.35f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.25f)
        .lfoHz (1, LfoShape::triangle(), 0.27f, LfoMode::Free).mod (M::Lfo2, pos (B), 0.25f)
        .filter (0, FT::LP24, 2200.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.35f, 1.0f, 0.9f, 1.2f)
        .chorus (0.5f, 0.5f, 0.6f).reverb (0.28f, 3.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "PULSE").mod (M::Macro2, pos (A), 0.25f).mod (M::Macro2, pos (B), 0.2f)
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "synthwave", "warm", "lush", "analog", "vintage", "wavetable" });

    b.add ("Pad", "Slow Sweep", "A wide unison saw pad whose filter slowly opens and closes over four bars, for trance breakdowns and synthwave. M1 cutoff, M2 resonance, M3 phaser, M4 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 5, 0.28f)
        .wave (B, "Basic Shapes", 0.5f, 0.6f).tune (B, 1).unison (B, 3, 0.25f)
        .filter (0, FT::LP24, 900.0f, 0.3f, 0.15f, 0.2f)
        .lfo (0, LfoShape::sine(), Bars4, LfoMode::Free).mod (M::Lfo1, cut (0), oct (2.2f))
        .env (0, 0.4f, 1.0f, 1.0f, 1.6f)
        .phaser (0.35f, 0.12f, 0.6f, 700.0f, 0.5f).reverb (0.3f, 3.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.4f)
        .macro (2, "PHASER").mod (M::Macro3, pid::PhaserMix, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "synthwave", "wide", "evolving", "wavetable", "unison" });

    b.add ("Pad", "Granular Cloud", "A soft, drifting cloud of grains through a glass pad, airy and textured. M1 position, M2 scatter, M3 grain size, M4 space.")
        .grain (A, "Glass Pad", 0.35f, 0.22f, 32.0f).cloud (A, 0.45f, 0.05f, 0.12f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.4f)
        .lfoHz (0, LfoShape::sine(), 0.06f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.25f)
        .env (0, 0.8f, 1.0f, 1.0f, 3.0f)
        .reverb (0.45f, 7.0f, 0.9f)
        .macro (0, "POSITION").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SCATTER").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.5f)
        .macro (2, "SIZE").mod (M::Macro3, oscParam (A, OscP::GrnSize), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "evolving", "airy", "glassy", "wavetable", "granular" });

    b.add ("Pad", "Cold Steel", "A tense, metallic pad of bowed metal with a ring-modulated edge, slowly spiralling through a frequency shifter, for thrillers and dark cinematic beds. M1 edge, M2 flanger, M3 space.")
        .sample (A, "Bowed Metal")
        .wave (B, "Ring Metal", 0.2f, 0.3f).tune (B, 1)
        .filter (0, FT::LP12, 3500.0f, 0.2f)
        .lfoHz (0, LfoShape::triangle(), 0.07f, LfoMode::Free).mod (M::Lfo1, pos (B), 0.15f)
        .env (0, 1.0f, 1.0f, 1.0f, 3.0f)
        .shifter (ShiftMode::Shift, 3.0f, 0.45f, 0.6f, 0.25f)
        .flanger (0.25f, 0.1f, 0.5f, 0.4f).reverb (0.45f, 6.0f, 0.85f)
        .macro (0, "EDGE").mod (M::Macro1, level (B), 0.4f).mod (M::Macro1, pos (B), 0.3f).mod (M::Macro1, pid::ShiftMix, 0.3f)
        .macro (1, "FLANGER").mod (M::Macro2, pid::FlangerMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "cinematic", "metallic", "eerie", "wavetable", "sample" });

    b.add ("Pad", "Lush Saws", "The big, wide, lush supersaw pad for trance, EDM and pop chords. M1 cutoff, M2 detune, M3 width, M4 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 7, 0.3f, 0.75f, 1.0f)
        .wave (B, "Basic Shapes", 0.5f, 0.65f).tune (B, 1).unison (B, 5, 0.34f, 0.75f, 1.0f)
        .sub (SubShape::Sine, -1, 0.45f)
        .filter (0, FT::LP12, 2200.0f, 0.08f, 0.0f, 0.3f)
        .env (1, 0.8f, 1.5f, 0.7f, 1.5f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.35f, 1.0f, 1.0f, 1.4f)
        .voices (10)
        .hyper (0.3f, 0.3f, 4, 0.4f).reverb (0.32f, 3.6f, 0.75f).eq (0.0f, 0.0f, 2.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "DETUNE").mod (M::Macro2, detuneOf (A), 0.3f).mod (M::Macro2, detuneOf (B), 0.3f)
        .macro (2, "WIDTH").mod (M::Macro3, pid::HyperDimension, 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "pop", "bright", "wide", "lush", "detuned", "wavetable", "unison" });

    b.add ("Pad", "Pale Breeze", "A hollow, breathy pad with a soft, pure tone an octave above, gentle and airy. Vibrato fades in. M1 upper tone, M2 tone, M3 space.")
        .sample (A, "Hollow Reed")
        .wave (B, "Flute", 0.5f, 0.45f).tune (B, 1)
        .filter (0, FT::LP12, 3000.0f, 0.1f)
        .env (0, 0.4f, 1.0f, 1.0f, 1.4f)
        .chorus (0.25f).reverb (0.3f, 3.0f)
        .macro (0, "UPPER").mod (M::Macro1, level (B), 0.35f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .autoVibrato (6.0f, 4.6f, 0.8f, 1.0f)
        .tags ({ "ambient", "airy", "soft", "hollow", "wavetable", "sample" });

    b.add ("Pad", "Stone Nave", "A huge, hollow, reverent chord held in a vast stone hall and heard from far away, for slow intros and church-like moments. M1 upper layer, M2 low layer an octave down, M3 space.")
        .sample (A, "Organ Hall")
        .wave (B, "Organ", 0.75f, 0.3f)
        .wave (C, "Organ", 0.2f, 0.4f).tune (C, -1)
        .env (0, 0.15f, 1.0f, 1.0f, 1.2f)
        .velocity (0.1f)
        .reverb (0.42f, 6.0f, 0.95f, 0.4f)
        .macro (0, "UPPER").mod (M::Macro1, level (B), 0.45f)
        .macro (1, "LOW").mod (M::Macro2, level (C), 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "cinematic", "dark", "hollow", "long", "wavetable", "sample" });

    b.add ("Pad", "Dusty Memory", "A warm, dusty lo-fi pad on worn tape with vinyl crackle, for chill hip-hop beats. M1 wobble, M2 crackle, M3 tone, M4 space.")
        .wave (A, "Electric Piano", 0.15f).unison (A, 2, 0.16f)
        .wave (B, "Analog Saw", 0.45f, 0.45f).tune (B, 0, 0, -6.0f)
        .sample (C, "Vinyl", 0.35f).fixedPitch (C).toFilter2 (C)
        .lfoHz (0, LfoShape::sine(), 0.6f, LfoMode::Free)
        .mod (M::Lfo1, fine (A), ct (18.0f), M::Macro1).mod (M::Lfo1, fine (B), ct (18.0f), M::Macro1)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).mod (M::Lfo2, fine (A), ct (2.0f)).mod (M::Lfo2, fine (B), ct (2.0f))
        .filter (0, FT::LP12, 1900.0f, 0.1f, 0.25f, 0.3f)
        .env (0, 0.25f, 1.5f, 0.8f, 1.6f)
        .dist (DistType::Tape, 0.35f, 0.7f, 0.6f).chorus (0.2f).reverb (0.28f, 2.8f)
        .macro (0, "WOBBLE", 0.5f)
        .macro (1, "CRACKLE").mod (M::Macro2, level (C), 0.4f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "hip-hop", "lo-fi", "warm", "vintage", "noisy", "wavetable", "sample", "unison" });

    b.add ("Pad", "Liquid", "A swirling, liquid pad of phasing, comb-filtered wavetables that move like water. M1 swirl, M2 flanger, M3 dark, M4 space.")
        .wave (A, "Phaser Sweep", 0.3f).unison (A, 3, 0.2f)
        .wave (B, "Comb Sweep", 0.4f, 0.5f).tune (B, -1)
        .lfoHz (0, LfoShape::sine(), 0.09f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.3f)
        .lfoHz (1, LfoShape::sine(), 0.06f, LfoMode::Free).mod (M::Lfo2, pos (B), 0.35f)
        .filter (0, FT::LP12, 7000.0f, 0.1f)
        .env (0, 0.6f, 1.0f, 1.0f, 2.2f)
        .flanger (0.3f, 0.07f, 0.6f, 0.45f).reverb (0.36f, 4.5f, 0.8f)
        .macro (0, "SWIRL").mod (M::Macro1, lfoRate (0), rateX2 * 3.0f).mod (M::Macro1, lfoRate (1), rateX2 * 3.0f)
        .macro (1, "FLANGER").mod (M::Macro2, pid::FlangerMix, 0.4f)
        .macro (2, "DARK").mod (M::Macro3, cut (0), -oct (3.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "wide", "evolving", "dreamy", "wavetable", "unison" });

    b.add ("Pad", "Aurora", "An airy, shimmering pad where every note of a chord settles on a different overtone. M1 overtone, M2 air, M3 echo, M4 space.")
        .wave (A, "Overtones", 0.1f)
        .wave (B, "Sine", 0.0f, 0.5f)
        .sample (C, "Air", 0.4f)
        .lfoHz (0, LfoShape::triangle(), 0.05f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.12f)
        .mod (M::Random, pos (A), 0.2f)
        .env (0, 1.2f, 1.0f, 1.0f, 3.5f)
        .delay (Quarter, 0.45f, 0.2f).reverb (0.5f, 8.0f, 0.9f, 0.3f)
        .macro (0, "OVERTONE").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "AIR").mod (M::Macro2, level (C), 0.4f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "evolving", "airy", "dreamy", "wavetable", "sample" });

    b.add ("Pad", "Dark Matter", "A low, dark, brooding pad with brown noise in it, for horror, drones and dark ambient. M1 opens it, M2 noise, M3 space.")
        .wave (A, "Resonant Saw", 0.3f).tune (A, -1).unison (A, 3, 0.22f, 0.7f, 0.3f)
        .wave (B, "Spectral Tilt", 0.15f, 0.6f)
        .noise (NoiseType::Brown, 0.25f, -0.3f, false, 0.3f)
        .filter (0, FT::LP24, 380.0f, 0.25f, 0.2f, 0.2f)
        .lfoHz (0, LfoShape::sine(), 0.08f, LfoMode::Free).mod (M::Lfo1, cut (0), oct (0.9f)).mod (M::Lfo1, pos (A), 0.2f)
        .env (0, 1.4f, 1.0f, 1.0f, 3.0f)
        .reverb (0.42f, 8.0f, 0.95f, 0.7f)
        .macro (0, "OPEN").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "NOISE").mod (M::Macro2, pid::NoiseLevel, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "cinematic", "dark", "deep", "noisy", "wavetable", "unison" });

    // =========================================================================================
    // Strings
    // =========================================================================================
    b.add ("Strings", "Analog Strings", "A warm, lush sampled vintage string machine with its ensemble chorus. M1 slower attack, M2 tone, M3 ensemble, M4 hall.")
        .sample (A, "Analog Strings")
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.25f, 1.0f, 1.0f, 0.9f)
        .chorus (0.35f, 0.5f, 0.5f).reverb (0.25f, 2.6f)
        .macro (0, "ATTACK").mod (M::Macro1, envP (0, EnvP::Attack), 0.25f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), -oct (3.0f))
        .macro (2, "ENSEMBLE").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "HALL").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "synthwave", "warm", "lush", "analog", "vintage", "sample" });

    b.add ("Pad", "Seventies Pad", "A lush, vintage seventies pad: saws through a thick triple chorus, for disco, soul and synthwave. M1 tone, M2 chorus, M3 phaser, M4 hall.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 3, 0.2f)
        .wave (B, "Basic Shapes", 0.5f, 0.7f).tune (B, 1).unison (B, 3, 0.2f)
        .filter (0, FT::HP12, 220.0f, 0.05f).filter (1, FT::LP12, 3800.0f, 0.08f)
        .env (0, 0.18f, 1.0f, 1.0f, 0.7f)
        .hyper (0.35f, 0.25f, 5, 0.6f, 0.5f).chorus (0.6f, 0.7f, 0.7f, 10.0f, 0.15f)
        .phaser (0.0f, 0.3f, 0.6f, 900.0f, 0.4f).reverb (0.22f, 2.4f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.5f))
        .macro (1, "CHORUS").mod (M::Macro2, pid::HyperMix, 0.4f)
        .macro (2, "PHASER").mod (M::Macro3, pid::PhaserMix, 0.5f)
        .macro (3, "HALL").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "synthwave", "warm", "wide", "lush", "vintage", "wavetable", "unison" });

    b.add ("Pad", "Late Vibrato", "A soft, warm, buzzing pad that eases in, with a gentle vibrato arriving late, for slow ballads. M1 slower attack, M2 tone, M3 hall.")
        .wave (A, "Strings", 0.4f).unison (A, 4, 0.2f, 0.8f, 1.0f)
        .wave (B, "Strings", 0.6f, 0.6f).tune (B, -1).unison (B, 2, 0.15f, 0.7f, 0.3f)
        .filter (0, FT::LP12, 2600.0f, 0.05f, 0.0f, 0.4f)
        .env (1, 1.2f, 1.5f, 0.7f, 1.0f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.9f, 1.0f, 1.0f, 1.2f)
        .reverb (0.3f, 3.0f, 0.75f)
        .macro (0, "ATTACK").mod (M::Macro1, envP (0, EnvP::Attack), 0.2f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f)).mod (M::Macro2, pos (A), 0.4f)
        .macro (2, "HALL").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .autoVibrato (7.0f, 5.2f, 0.7f, 1.2f)
        .tags ({ "downtempo", "warm", "soft", "smooth", "wavetable", "unison" });

    b.add ("Pluck", "Quick Pick", "Short, dark, muted plucks in a hall, for quiet staccato patterns and soft film cues. Play harder for a brighter pluck. M1 length, M2 tone, M3 hall.")
        .wave (A, "Strings", 0.5f)
        .wave (B, "Pluck Decay", 0.3f, 0.6f)
        .filter (0, FT::LP12, 900.0f, 0.1f, 0.0f, 0.5f)
        .env (1, 0.001f, 0.12f, 0.0f, 0.12f).mod (M::Env2, cut (0), oct (3.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.32f, 0.0f, 0.25f)
        .reverb (0.26f, 1.8f, 0.6f)
        .macro (0, "LENGTH").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "HALL").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "cinematic", "dark", "plucky", "short", "velocity", "wavetable" });

    b.add ("Pad", "Scoring Stage", "A full, wide, cinematic chord over three octaves in a large hall, for film cues and emotional builds. The mod wheel adds brightness for swells. M1 upper octave, M2 lower octave, M3 hall.")
        .sample (A, "Analog Strings")
        .wave (B, "Strings", 0.5f, 0.55f).tune (B, 1).unison (B, 4, 0.22f, 0.8f, 1.0f)
        .wave (C, "Strings", 0.3f, 0.5f).tune (C, -1).unison (C, 2, 0.15f, 0.7f, 0.3f)
        .filter (0, FT::LP12, 3200.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .env (0, 0.45f, 1.0f, 1.0f, 1.4f)
        .voices (10)
        .reverb (0.38f, 4.2f, 0.85f, 0.45f).eq (1.5f, 0.0f, 2.0f)
        .macro (0, "HIGHS").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "LOWS").mod (M::Macro2, level (C), 0.35f)
        .macro (2, "HALL").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "cinematic", "warm", "wide", "lush", "mod-wheel", "wavetable", "sample", "unison" });

    b.add ("Pad", "Nervous Tremolo", "A tense, shivering pad with a fast, nervous tremolo, for suspense and thriller cues. M1 tremolo depth, M2 tremolo speed, M3 hall.")
        .wave (A, "Strings", 0.55f).unison (A, 4, 0.2f)
        .sample (B, "Analog Strings", 0.6f)
        .lfoHz (0, LfoShape::triangle(), 11.0f, LfoMode::Trigger).lfoSmooth (0, 0.05f)
        .modUni (M::Lfo1, pid::AmpLevel, -0.55f, M::Macro1)
        .filter (0, FT::LP12, 4200.0f, 0.05f)
        .env (0, 0.08f, 1.0f, 1.0f, 0.5f)
        .reverb (0.3f, 2.8f)
        .macro (0, "TREMOLO", 0.8f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "HALL").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "cinematic", "eerie", "rhythmic", "wavetable", "sample", "unison" });

    b.add ("Lead", "Singing Line", "A singing, expressive solo line for slow melodies, with a rasp of noise in it. Overlap notes to slide; vibrato fades in. M1 tone, M2 noise, M3 hall.")
        .wave (A, "Strings", 0.6f)
        .noise (NoiseType::Pink, 0.08f, 0.4f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.09f, 0.4f, 0.9f, 0.3f)
        .mono (0.07f)
        .reverb (0.28f, 2.6f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "NOISE").mod (M::Macro2, pid::NoiseLevel, 0.3f)
        .macro (2, "HALL").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .autoVibrato (16.0f, 5.6f, 0.3f, 0.6f).wheelVibrato (25.0f)
        .tags ({ "cinematic", "organic", "smooth", "velocity", "mod-wheel", "wavetable", "glide", "mono" });

    // =========================================================================================
    // Bells
    // =========================================================================================
    b.add ("Bells", "FM Bell", "A clear, bright digital FM bell that clangs when struck and rings pure, for pop and R&B melodies. Play harder for more clang. M1 clang, M2 chorus, M3 space.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 10, -31.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.1f)
        .env (1, 0.001f, 1.6f, 0.0f, 1.6f).mod (M::Env2, xmodOf (A), 0.32f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .env (0, 0.001f, 3.5f, 0.0f, 2.5f).envShape (0, 0.0f, -0.4f, -0.4f)
        .chorus (0.2f).reverb (0.32f, 3.5f, 0.8f)
        .macro (0, "CLANG").mod (M::Macro1, xmodOf (A), 0.25f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "pop", "r&b", "bright", "clean", "glassy", "digital", "velocity", "wavetable", "fm" });

    b.add ("Bells", "Glass Bells", "Soft glass struck with a mallet with a high sine singing on top, delicate and airy. M1 glass, M2 echo, M3 space.")
        .wave (A, "Glass", 0.55f)
        .sample (B, "Glass Hit", 0.55f)
        .wave (C, "Sine", 0.0f, 0.35f).tune (C, 2)
        .mod (M::Velocity, pos (A), 0.2f)
        .env (0, 0.001f, 2.6f, 0.0f, 2.0f)
        .delay (EighthD, 0.3f, 0.15f).reverb (0.36f, 4.0f, 0.85f)
        .macro (0, "GLASS").mod (M::Macro1, pos (A), -0.5f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "pop", "airy", "soft", "glassy", "velocity", "wavetable", "sample" });

    b.add ("Bells", "Tower Bell", "A huge, deep church bell, rich at the strike and long in the ring, for dramatic and cinematic moments. M1 strike, M2 space.")
        .sample (A, "Bell")
        .wave (B, "Bell Tones", 0.5f, 0.5f)
        .env (1, 0.001f, 2.0f, 0.0f, 2.0f).mod (M::Env2, pos (B), 0.4f)
        .env (0, 0.001f, 5.0f, 0.0f, 3.0f)
        .reverb (0.34f, 4.5f, 0.9f)
        .macro (0, "STRIKE").mod (M::Macro1, pos (B), 0.3f).mod (M::Macro1, level (B), 0.2f)
        .macro (1, "SPACE").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .tags ({ "cinematic", "metallic", "deep", "long", "wavetable", "sample" });

    b.add ("Bells", "Crystal", "Thin, icy, ring-modulated chimes with a long echo, metallic and cold. M1 metal, M2 echo, M3 space.")
        .wave (A, "Ring Metal", 0.35f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, 1)
        .env (1, 0.001f, 0.4f, 0.0f, 0.4f).mod (M::Env2, pos (A), 0.3f)
        .filter (0, FT::HP12, 300.0f, 0.05f)
        .env (0, 0.001f, 1.8f, 0.0f, 1.5f)
        .delay (Eighth, 0.4f, 0.22f).reverb (0.4f, 5.0f, 0.9f, 0.3f)
        .macro (0, "METAL").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "metallic", "glassy", "thin", "eerie", "wavetable" });

    b.add ("Bells", "Lullaby Bell", "A small, sweet, twinkly bell for lullabies, intros and soft hooks. Play harder for more sparkle. M1 body, M2 room.")
        .sample (A, "Music Box")
        .wave (B, "Basic Shapes", 0.2f, 0.5f)
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 1.6f, 0.0f, 0.9f)
        .reverb (0.26f, 2.4f)
        .macro (0, "BODY").mod (M::Macro1, level (B), 0.35f)
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .tags ({ "pop", "plucky", "soft", "short", "velocity", "wavetable", "sample" });

    b.add ("Bells", "Bronze Clang", "Bright, clanging bronze strikes, each tuned a little differently from the last, metallic and exotic. M1 clang, M2 bronze, M3 room.")
        .wave (A, "Bell Tones", 0.75f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 4, 37.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.12f)
        .env (1, 0.001f, 0.6f, 0.0f, 0.6f).mod (M::Env2, xmodOf (A), 0.2f)
        .modBi (M::Random, fine (A), ct (8.0f))
        .env (0, 0.001f, 2.2f, 0.0f, 1.6f)
        .reverb (0.3f, 3.0f, 0.7f)
        .macro (0, "CLANG").mod (M::Macro1, xmodOf (A), 0.25f)
        .macro (1, "BRONZE").mod (M::Macro2, pos (A), -0.5f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "bright", "metallic", "percussive", "wavetable", "fm" });

    b.add ("Bells", "Lounge Pulse", "A soft, round, mellow struck tone with a pulsing tremolo, for lounge, lo-fi and neo-soul chords. Play harder for more ring. M1 tremolo depth, M2 tremolo speed, M3 room.")
        .wave (A, "Sine")
        .wave (B, "Glass", 0.0f, 0.4f)
        .mod (M::Velocity, level (B), 0.3f)
        .env (0, 0.001f, 3.0f, 0.0f, 1.2f)
        .lfoHz (0, LfoShape::sine(), 5.0f, LfoMode::Free).modUni (M::Lfo1, pid::AmpLevel, -0.4f, M::Macro1)
        .reverb (0.24f, 2.4f)
        .macro (0, "PULSE", 0.6f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "lo-fi", "downtempo", "warm", "soft", "velocity", "wavetable" });

    b.add ("Bells", "Ice Bells", "Tiny, icy, very bright bells in a frozen cave, each note landing on its own overtone. M1 overtone, M2 echo, M3 space.")
        .wave (A, "Overtones", 0.3f)
        .wave (B, "Overtones", 0.55f, 0.6f).tune (B, 1)
        .mod (M::Random, pos (A), 0.25f).mod (M::Velocity, pos (B), 0.2f)
        .env (0, 0.001f, 1.2f, 0.0f, 1.2f)
        .delay (Eighth, 0.5f, 0.3f).reverb (0.42f, 6.0f, 0.9f, 0.25f)
        .macro (0, "OVERTONE").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayFb, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "cinematic", "bright", "glassy", "thin", "velocity", "wavetable" });

    b.add ("Bells", "Chime Garden", "Sparkling glass chimes scattered wide across the stereo field in triplet echoes, for dreamy intros. M1 scatter, M2 echo, M3 space.")
        .sample (A, "Glass Hit")
        .wave (B, "Bell Tones", 0.3f, 0.4f).tune (B, 1)
        .modBi (M::Random, pid::VoicePan, 0.9f, M::Macro1)
        .env (0, 0.001f, 3.0f, 0.0f, 2.0f)
        .delay (EighthT, 0.55f, 0.3f).reverb (0.45f, 6.0f, 0.9f)
        .macro (0, "SCATTER", 0.8f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "wide", "airy", "glassy", "dreamy", "wavetable", "sample" });

    // =========================================================================================
    // Texture
    // =========================================================================================
    b.add ("Texture", "Ocean Drift", "Ocean surf rolling under a slow harmonic drone, calm and wide. M1 waves, M2 drone, M3 space.")
        .sample (A, "Ocean").fixedPitch (A)
        .wave (B, "Sine Octaves", 0.3f, 0.5f).unison (B, 2, 0.12f)
        .lfoHz (0, LfoShape::sine(), 0.07f, LfoMode::Free).mod (M::Lfo1, pos (B), 0.25f)
        .env (0, 1.5f, 1.0f, 1.0f, 4.0f)
        .reverb (0.4f, 6.0f, 0.9f)
        .macro (0, "WAVES").mod (M::Macro1, level (A), -0.5f)
        .macro (1, "DRONE").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "wide", "organic", "noisy", "wavetable", "sample", "unison" });

    b.add ("Texture", "Rain Room", "Rain on the window and a struck note dissolving into grains, cosy and melancholy for lo-fi. M1 rain, M2 grains, M3 echo, M4 space.")
        .sample (A, "Rain", 0.7f).fixedPitch (A)
        .grain (B, "Felt Piano", 0.15f, 0.3f, 6.0f, 0.7f).cloud (B, 0.3f, 0.0f, 0.0f, 1.0f)
        .env (0, 0.8f, 1.0f, 1.0f, 3.0f)
        .delay (QuarterD, 0.5f, 0.25f).reverb (0.45f, 6.0f, 0.9f)
        .macro (0, "RAIN").mod (M::Macro1, level (A), -0.6f)
        .macro (1, "GRAINS").mod (M::Macro2, oscParam (B, OscP::GrnDensity), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "lo-fi", "ambient", "organic", "noisy", "dreamy", "sample", "granular" });

    b.add ("Texture", "Wind Tunnel", "Cold wind whistling through a resonant pipe over a low hum, bleak and lonely. M1 whistle, M2 gusts, M3 hum, M4 space.")
        .sample (A, "Wind").fixedPitch (A)
        .wave (B, "Resonant Saw", 0.2f, 0.4f).tune (B, -2).unison (B, 2, 0.1f, 0.7f, 0.3f).toFilter2 (B)
        .filter (0, FT::BP12, 700.0f, 0.55f, 0.0f, 0.5f)
        .lfoHz (0, LfoShape::sine(), 0.25f, LfoMode::Free).lfoRandom (0, true).mod (M::Lfo1, cut (0), oct (1.5f))
        .env (0, 1.2f, 1.0f, 1.0f, 3.0f)
        .reverb (0.4f, 7.0f, 0.95f, 0.5f)
        .macro (0, "WHISTLE").mod (M::Macro1, reso (0), 0.35f)
        .macro (1, "GUSTS").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "HUM").mod (M::Macro3, level (B), 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "cinematic", "airy", "noisy", "eerie", "wavetable", "sample", "unison" });

    b.add ("Texture", "Frozen Moment", "One moment of a struck note frozen and smeared into a soft, still pad. M1 moves the moment, M2 grain size, M3 scatter, M4 space.")
        .grain (A, "Felt Piano", 0.08f, 0.35f, 22.0f).cloud (A, 0.12f, 0.0f, 0.02f, 0.9f)
        .lfoHz (0, LfoShape::sine(), 0.05f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.04f)
        .env (0, 0.5f, 1.0f, 1.0f, 4.0f)
        .reverb (0.5f, 9.0f, 0.95f, 0.4f)
        .macro (0, "POSITION").mod (M::Macro1, pos (A), 0.1f).mod (M::Macro1, level (A), 0.2f)   // within the sounding part, louder as it fades
        .macro (1, "SIZE").mod (M::Macro2, oscParam (A, OscP::GrnSize), 0.25f)
        .macro (2, "SCATTER").mod (M::Macro3, oscParam (A, OscP::GrnSpray), 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "evolving", "soft", "dreamy", "granular" });

    b.add ("Texture", "Granular Voices", "Two choirs taken apart into grains, some backwards: haunting, wordless and shifting. M1 position, M2 scatter, M3 reverse, M4 space.")
        .grain (A, "Vocal Mist", 0.4f, 0.18f, 35.0f).cloud (A, 0.5f, 0.03f, 0.2f, 1.0f, 0.3f)
        .grain (B, "Choir Ooh", 0.3f, 0.3f, 14.0f, 0.5f).tune (B, 1).cloud (B, 0.4f, 0.0f, 0.1f, 1.0f)
        .env (0, 1.0f, 1.0f, 1.0f, 3.5f)
        .reverb (0.45f, 7.0f, 0.9f)
        .macro (0, "POSITION").mod (M::Macro1, pos (A), 0.4f).mod (M::Macro1, pos (B), 0.4f)
        .macro (1, "SCATTER").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.4f)
        .macro (2, "REVERSE").mod (M::Macro3, oscParam (A, OscP::GrnReverse), 0.7f).mod (M::Macro3, oscParam (B, OscP::GrnReverse), 1.0f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "experimental", "evolving", "eerie", "granular" });

    b.add ("Texture", "Metal Fog", "Slow, half-reversed grains of bowed metal in a huge space, cold and unsettling. M1 pitch drift, M2 edge, M3 flanger, M4 space.")
        .grain (A, "Bowed Metal", 0.5f, 0.4f, 12.0f).cloud (A, 0.6f, 0.08f, -0.1f, 1.0f, 0.5f)
        .wave (B, "Ring Metal", 0.15f, 0.25f).tune (B, -1)
        .filter (0, FT::LP12, 4000.0f, 0.1f)
        .env (0, 1.5f, 1.0f, 1.0f, 4.0f)
        .flanger (0.25f, 0.05f, 0.7f, 0.5f).reverb (0.5f, 10.0f, 1.0f, 0.5f)
        .macro (0, "DRIFT").mod (M::Macro1, oscParam (A, OscP::GrnPitchRand), 0.3f)
        .macro (1, "EDGE").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "FLANGER").mod (M::Macro3, pid::FlangerMix, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "cinematic", "metallic", "eerie", "long", "wavetable", "granular" });

    b.add ("Texture", "Abyss", "A very low, dark drone that shifts slowly, for horror and thriller tension that never resolves. M1 opens it, M2 movement, M3 space.")
        .sample (A, "Deep Drone")
        .wave (B, "Fractal", 0.2f, 0.4f).tune (B, -2)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -2)
        .lfoHz (0, LfoShape::sine(), 0.04f, LfoMode::Free).mod (M::Lfo1, pos (B), 0.4f)
        .lfoHz (1, LfoShape::triangle(), 0.03f, LfoMode::Free).mod (M::Lfo2, cut (0), oct (1.2f))
        .filter (0, FT::LP24, 900.0f, 0.2f)
        .env (0, 2.0f, 1.0f, 1.0f, 5.0f)
        .reverb (0.45f, 12.0f, 1.0f, 0.7f)
        .macro (0, "OPEN").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "MOVEMENT").mod (M::Macro2, lfoRate (0), rateX2 * 3.0f).mod (M::Macro2, lfoRate (1), rateX2 * 3.0f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.3f)
        .tags ({ "cinematic", "dark", "evolving", "deep", "eerie", "wavetable", "sample" });

    b.add ("Texture", "Air Choir", "Breathy air and a distant, ghostly granular choir, soft and airy. M1 breath, M2 choir position, M3 space.")
        .sample (A, "Air", 0.5f)
        .grain (B, "Choir Ooh", 0.35f, 0.25f, 24.0f).cloud (B, 0.35f, 0.0f, 0.1f, 1.0f)
        .filter (0, FT::HP12, 250.0f, 0.05f)
        .env (0, 1.2f, 1.0f, 1.0f, 3.5f)
        .reverb (0.5f, 8.0f, 0.9f, 0.3f)
        .macro (0, "BREATH").mod (M::Macro1, level (A), 0.35f)
        .macro (1, "POSITION").mod (M::Macro2, pos (B), 0.5f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "airy", "soft", "dreamy", "sample", "granular" });

    b.add ("Texture", "Dust Cloud", "Sparse, sparkling plucked grains that echo around the note you hold, delicate and twinkly. M1 density, M2 scatter, M3 echo, M4 space.")
        .grain (A, "Kalimba", 0.05f, 0.09f, 14.0f).cloud (A, 0.15f, 0.0f, 0.0f, 1.0f)
        .grain (B, "Glass Hit", 0.02f, 0.12f, 6.0f, 0.6f).tune (B, 1).cloud (B, 0.1f, 0.0f, 0.0f, 1.0f)
        .env (0, 0.3f, 1.0f, 1.0f, 3.0f)
        .delay (EighthT, 0.55f, 0.3f).reverb (0.45f, 6.0f, 0.9f)
        .macro (0, "DENSITY").mod (M::Macro1, oscParam (A, OscP::GrnDensity), 0.3f).mod (M::Macro1, oscParam (B, OscP::GrnDensity), 0.3f)
        .macro (1, "SCATTER").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "experimental", "evolving", "organic", "granular" });

    b.add ("Texture", "Old Radio", "A buzzing chord on a worn, crackly old record heard through a tiny speaker: lo-fi, warbly and thin. M1 warble, M2 crackle, M3 fidelity.")
        .sample (A, "Vinyl").fixedPitch (A)
        .wave (B, "Organ", 0.5f, 0.5f)
        .lfoHz (0, LfoShape::sine(), 0.5f, LfoMode::Free).mod (M::Lfo1, fine (B), ct (24.0f), M::Macro1)
        .filter (0, FT::BP12, 1400.0f, 0.25f)
        .env (0, 0.3f, 1.0f, 1.0f, 1.0f)
        .dist (DistType::Tape, 0.5f, 0.8f, 0.5f).reverb (0.2f, 1.5f, 0.4f)
        .macro (0, "WARBLE", 0.5f)
        .macro (1, "CRACKLE").mod (M::Macro2, level (A), -0.6f)
        .macro (2, "FIDELITY").mod (M::Macro3, reso (0), -0.25f).mod (M::Macro3, filterParam (0, FltP::Mix), -0.7f)
        .tags ({ "hip-hop", "lo-fi", "thin", "vintage", "noisy", "wavetable", "sample" });

    // =========================================================================================
    // Vocal
    // =========================================================================================
    b.add ("Vocal", "Choir Aah", "A warm, full mixed choir singing an open aah vowel. Vibrato fades in. M1 brightness, M2 chorus, M3 space.")
        .sample (A, "Choir Aah")
        .wave (B, "Choir", 0.9f, 0.35f).unison (B, 3, 0.18f)
        .env (0, 0.3f, 1.0f, 1.0f, 1.0f)
        .chorus (0.25f).reverb (0.38f, 4.5f, 0.85f)
        .macro (0, "BRIGHT").mod (M::Macro1, level (B), 0.35f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .autoVibrato (5.0f, 5.0f, 0.8f, 1.0f)
        .tags ({ "cinematic", "warm", "lush", "organic", "wavetable", "sample", "unison" });

    b.add ("Vocal", "Choir Ooh", "A soft, closed-vowel ooh choir for quiet moments and R&B backgrounds. M1 opens the vowel, M2 tone, M3 space.")
        .sample (A, "Choir Ooh")
        .wave (B, "Choir", 0.1f, 0.35f).unison (B, 3, 0.16f)
        .filter (0, FT::LP12, 2800.0f, 0.05f)
        .env (0, 0.4f, 1.0f, 1.0f, 1.2f)
        .reverb (0.4f, 5.0f, 0.9f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (B), 0.8f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "cinematic", "r&b", "warm", "soft", "organic", "wavetable", "sample", "unison" });

    b.add ("Vocal", "Vowel Morph", "A talking, voice-like tone that cycles through the vowels A-E-I-O-U every two bars. The mod wheel steers the vowel. M1 vowel, M2 chorus, M3 space.")
        .wave (A, "Vowels", 0.5f).unison (A, 3, 0.16f)
        .lfo (0, LfoShape::triangle(), Bars2, LfoMode::Free).mod (M::Lfo1, pos (A), 0.45f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .env (0, 0.2f, 1.0f, 1.0f, 0.8f)
        .chorus (0.3f).reverb (0.3f, 3.0f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (A), -0.4f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "evolving", "digital", "mod-wheel", "wavetable", "unison" });

    b.add ("Vocal", "Formant Pad", "A singing, vowel-shaped pad of saws drifting between vowels, like a synthetic choir. The mod wheel picks the vowel. M1 vowel, M2 throat size, M3 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 5, 0.26f)
        .wave (B, "Basic Shapes", 0.5f, 0.6f).tune (B, -1)
        .filter (0, FT::LP12, 3500.0f, 0.1f)                        // the saws' fizz kept down, as the formant filter did
        .vowel (0.8f, 0.65f, 0.0f, 0.12f, 0.25f)                  // drifting on its own between A and E
        .mod (M::ModWheel, pid::VowelVowel, 0.6f)
        .env (0, 0.35f, 1.0f, 1.0f, 1.2f)
        .reverb (0.32f, 3.5f)
        .macro (0, "VOWEL").mod (M::Macro1, pid::VowelVowel, 0.6f)
        .macro (1, "THROAT").mod (M::Macro2, pid::VowelShift, -0.25f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "evolving", "hollow", "smooth", "mod-wheel", "wavetable", "unison" });

    b.add ("Vocal", "Vocal Mist", "Wordless, breathy voices dissolving into echo, airy and dreamy. M1 breath, M2 echo, M3 space.")
        .sample (A, "Vocal Mist")
        .sample (B, "Air", 0.35f)
        .env (0, 0.8f, 1.0f, 1.0f, 2.5f)
        .delay (Quarter, 0.4f, 0.2f).reverb (0.45f, 7.0f, 0.9f)
        .macro (0, "BREATH").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "airy", "soft", "dreamy", "sample" });

    {
        static const float speech[8] = { 0.1f, 0.7f, 0.35f, 0.9f, 0.2f, 0.55f, 1.0f, 0.4f };
        b.add ("Vocal", "Robot Voice", "A robotic, vocoder-style voice stepping through eight syllables per half bar. M1 talk speed, M2 slur, M3 crush.")
            .wave (A, "Vocoder Bands", 0.0f, 1.0f).unison (A, 2, 0.08f)
            .lfo (0, LfoShape::steps (8, speech), Half, LfoMode::Trigger).lfoSmooth (0, 0.15f).modUni (M::Lfo1, pos (A), 0.9f)
            .env (0, 0.005f, 0.3f, 1.0f, 0.12f)
            .mono (0.0f)
            .dist (DistType::Bitcrush, 0.2f, 0.0f).delay (Eighth, 0.25f, 0.12f)
            .macro (0, "TALK RATE").mod (M::Macro1, lfoRate (0), rateX2)
            .macro (1, "SLUR").mod (M::Macro2, lfoParam (0, LfoP::Smooth), 0.5f)
            .macro (2, "CRUSH").mod (M::Macro3, pid::DistMix, 0.7f)
        .tags ({ "electro", "digital", "glitchy", "rhythmic", "wavetable", "unison", "mono" });
    }

    b.add ("Vocal", "Yai Bass", "A funky talking bass that says \"yai\" on every note, for electro, funk and dubstep. M1 mouth, M2 word length, M3 drive.")
        .wave (A, "Talk Box", 0.0f).tune (A, -1)
        .wave (B, "Basic Shapes", 0.5f, 0.5f).tune (B, -1)
        .sub (SubShape::Sine, -1, 0.6f, true)
        .filter (0, FT::Formant, 900.0f, 0.45f).morph (0, 0.0f)
        .env (1, 0.12f, 0.35f, 0.3f, 0.2f).mod (M::Env2, pos (A), 0.7f).mod (M::Env2, morphOf (0), 0.5f)
        .env (0, 0.004f, 0.5f, 0.9f, 0.12f)
        .mono (0.05f)
        .dist (DistType::Tube, 0.4f, 0.7f)
        .macro (0, "MOUTH").mod (M::Macro1, morphOf (0), 0.4f)
        .macro (1, "WORD").mod (M::Macro2, envP (1, EnvP::Attack), 0.2f).mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "dubstep", "electro", "punchy", "hollow", "dry", "wavetable", "mono" });

    b.add ("Vocal", "Monks", "Low, dark male voices chanting in a stone hall, solemn and ancient. Vibrato arrives slowly. M1 vowel, M2 tone, M3 space.")
        .wave (A, "Choir", 0.3f).tune (A, -1).unison (A, 4, 0.2f, 0.7f, 0.35f)
        .wave (B, "Formant Sweep", 0.15f, 0.5f).tune (B, -1)
        .filter (0, FT::LP12, 1400.0f, 0.1f)
        .lfoHz (0, LfoShape::sine(), 0.1f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.2f)
        .env (0, 0.5f, 1.0f, 1.0f, 1.5f)
        .reverb (0.45f, 7.0f, 0.95f, 0.5f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (A), 0.5f).mod (M::Macro1, pos (B), 0.3f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .autoVibrato (5.0f, 4.6f, 1.0f, 1.5f)
        .tags ({ "cinematic", "dark", "deep", "eerie", "wavetable", "unison" });
}

} // namespace cnoidal::bank
