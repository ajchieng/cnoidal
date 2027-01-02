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
    b.add ("Pad", "Warm Analog", "A warm analog pad: three saws and a rounder wave an octave down, filtered by a low-pass that opens as each chord starts, then slowly breathes. M1 cutoff, M2 detune, M3 chorus, M4 space.")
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

    b.add ("Pad", "Evolving Tables", "Two wavetables, one an octave down, drifting through their harmonics at different speeds, fourteen and twenty-five seconds a cycle, so the pad never quite repeats. The mod wheel pushes the scan. M1 scan, M2 dark, M3 echo, M4 space.")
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

    b.add ("Pad", "Velvet", "A sampled warm pad with a quiet layer of detuned saws for definition, chorused, taking most of a second to fade in. M1 saws, M2 tone, M3 space.")
        .sample (A, "Warm Pad")
        .wave (B, "Analog Saw", 0.6f, 0.35f).unison (B, 3, 0.2f)
        .filter (0, FT::LP12, 1800.0f, 0.08f, 0.0f, 0.3f)
        .env (0, 0.7f, 1.0f, 1.0f, 2.0f)
        .chorus (0.3f).reverb (0.32f, 4.0f, 0.75f)
        .macro (0, "SAWS").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "hip-hop", "r&b", "warm", "soft", "lush", "smooth", "wavetable", "sample", "unison" });

    b.add ("Pad", "Glass Cathedral", "A glassy pad in a huge reverb: the glass sample under a glass wavetable an octave higher, turning slowly, with dotted-quarter echoes and a seven-second tail. M1 glass, M2 echo, M3 space.")
        .sample (A, "Glass Pad")
        .wave (B, "Glass", 0.4f, 0.4f).tune (B, 1)
        .lfoHz (0, LfoShape::sine(), 0.1f, LfoMode::Free).mod (M::Lfo1, pos (B), 0.3f)
        .env (0, 0.6f, 1.0f, 1.0f, 3.0f)
        .delay (QuarterD, 0.4f, 0.18f).reverb (0.45f, 7.0f, 0.9f, 0.35f)
        .macro (0, "GLASS").mod (M::Macro1, level (B), 0.35f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "cinematic", "glassy", "lush", "long", "wavetable", "sample" });

    b.add ("Pad", "Shimmer Rise", "A pad whose high sparkle blooms a few seconds into each chord, with a pitch shifter sending octaves climbing into a nine-second hall. M1 sparkle, M2 width, M3 space.")
        .sample (A, "Shimmer")
        .wave (B, "Shimmer", 0.2f, 0.5f)
        .env (1, 2.5f, 2.0f, 1.0f, 2.0f).mod (M::Env2, pos (B), 0.7f)
        .env (0, 1.0f, 1.0f, 1.0f, 3.5f)
        .hyper (0.25f, 0.3f, 4, 0.5f).pitchFx (12, 0.18f, 0.35f, 0.6f, 90.0f).reverb (0.5f, 9.0f, 0.95f, 0.3f)
        .macro (0, "SPARKLE").mod (M::Macro1, level (B), 0.2f).mod (M::Macro1, pid::ReverbHighCut, 0.2f).mod (M::Macro1, pid::PitchMix, 0.25f)
        .macro (1, "WIDTH").mod (M::Macro2, pid::HyperMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "bright", "evolving", "airy", "dreamy", "wavetable", "sample" });

    b.add ("Pad", "Deep Space", "A dark drone pad: a sampled drone, an octave-down sine and a slowly turning wavetable through a phaser, with a ten-second reverb tail. M1 opens it, M2 phaser, M3 space.")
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

    b.add ("Pad", "PWM Drift", "An analog pad of two pulse waves ten cents apart, their widths drifting at different rates, over a triangle sub and a thick chorus. M1 cutoff, M2 pulse depth, M3 chorus, M4 space.")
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

    b.add ("Pad", "Slow Sweep", "A unison saw pad: saws and their upper octave under a resonant filter that opens and closes once every four bars, through a phaser. M1 cutoff, M2 resonance, M3 phaser, M4 space.")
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

    b.add ("Pad", "Granular Cloud", "A cloud of overlapping grains drifting slowly through the sampled glass pad, over a steady sine, in a seven-second reverb. M1 position, M2 scatter, M3 grain size, M4 space.")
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

    b.add ("Pad", "Cold Steel", "Sampled bowed metal with a ring-modulated edge an octave above: a bright, metallic pad, flanged and slowly spiralling through a frequency shifter. M1 edge, M2 flanger, M3 space.")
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

    b.add ("Pad", "Lush Saws", "A wide supersaw pad: seven detuned saws with five more an octave up, over a sine sub, the filter opening a little while you hold. M1 cutoff, M2 detune, M3 width, M4 space.")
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

    b.add ("Pad", "Pale Breeze", "A hollow pad of one sampled tone with a pure wavetable voice an octave above it, lightly chorused. Vibrato fades in. M1 upper tone, M2 tone, M3 space.")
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

    b.add ("Pad", "Stone Nave", "A huge held chord heard from the back of a stone nave: a dark sampled tone and two wavetable layers in a six-second hall. M1 upper layer, M2 low layer an octave down, M3 space.")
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

    b.add ("Pad", "Dusty Memory", "A lo-fi pad on worn tape: a wavetable tone and a saw six cents flat, saturated and wobbling in pitch, over sampled vinyl crackle. M1 wobble, M2 crackle, M3 tone, M4 space.")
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

    b.add ("Pad", "Liquid", "Phasing and comb-filtered wavetables, the comb an octave down, drifting at two different rates, lightly flanged, so this bright pad swirls like water. M1 swirl, M2 flanger, M3 dark, M4 space.")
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

    b.add ("Pad", "Aurora", "Each note of a chord settles on its own overtone in this pad, over a sine and sampled air, swelling in over nearly two seconds. M1 overtone, M2 air, M3 echo, M4 space.")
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

    b.add ("Pad", "Dark Matter", "A low, brooding pad: resonant saws an octave down and brown noise under a closed low-pass that slowly breathes open and shut, into an eight-second reverb. M1 opens it, M2 noise, M3 space.")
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
    b.add ("Strings", "Analog Strings", "A sampled analog string machine played through its chorus, easing in over about a quarter second and sustaining while held. M1 slower attack, M2 tone, M3 ensemble, M4 hall.")
        .sample (A, "Analog Strings")
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.25f, 1.0f, 1.0f, 0.9f)
        .chorus (0.35f, 0.5f, 0.5f).reverb (0.25f, 2.6f)
        .macro (0, "ATTACK").mod (M::Macro1, envP (0, EnvP::Attack), 0.25f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), -oct (3.0f))
        .macro (2, "ENSEMBLE").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "HALL").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "synthwave", "warm", "lush", "analog", "vintage", "sample" });

    b.add ("Pad", "Seventies Pad", "A bright seventies pad: six saws, three an octave up, through a thick triple chorus, spread wider still, with the lows trimmed by a high-pass. M1 tone, M2 chorus, M3 phaser, M4 hall.")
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

    b.add ("Pad", "Late Vibrato", "A buzzing chord pad of six detuned voices, two an octave down, easing in over half a second with a vibrato arriving late. M1 slower attack, M2 tone, M3 hall.")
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

    b.add ("Pluck", "Quick Pick", "Short, muted plucks in a hall: two wavetable tones under a quickly closing low-pass, for quiet staccato patterns. Play harder for a brighter pluck. M1 length, M2 tone, M3 hall.")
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

    b.add ("Pad", "Scoring Stage", "A full, wide chord pad spread over three octaves: the sampled string machine with two detuned wavetable layers above and below, in a large hall. The mod wheel adds brightness for swells. M1 upper octave, M2 lower octave, M3 hall.")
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

    b.add ("Pad", "Nervous Tremolo", "A held chord shivering with a fast, nervous tremolo, eleven pulses a second, over a sampled string machine and a detuned wavetable. M1 tremolo depth, M2 tremolo speed, M3 hall.")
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

    b.add ("Lead", "Singing Line", "A singing lead with a rasp of pink noise in its tone and a hall behind it, opening brighter on hard notes. Overlap notes to slide; vibrato fades in. M1 tone, M2 noise, M3 hall.")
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
    b.add ("Bells", "FM Bell", "A digital FM bell: a sine struck by an inharmonic sine partner, clanging at first, then ringing pure as that fades, lightly chorused. Play harder for more clang. M1 clang, M2 chorus, M3 space.")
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

    b.add ("Bells", "Glass Bells", "Struck glass bells: a glass wavetable, a sampled glass hit and a sine two octaves up singing on top, ringing into a dotted-eighth echo. M1 glass, M2 echo, M3 space.")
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

    b.add ("Bells", "Tower Bell", "A large church bell, rich at the strike and long in the ring: a sampled bell layered with a bell-tone wavetable. M1 strike, M2 space.")
        .sample (A, "Bell")
        .wave (B, "Bell Tones", 0.5f, 0.5f)
        .env (1, 0.001f, 2.0f, 0.0f, 2.0f).mod (M::Env2, pos (B), 0.4f)
        .env (0, 0.001f, 5.0f, 0.0f, 3.0f)
        .reverb (0.34f, 4.5f, 0.9f)
        .macro (0, "STRIKE").mod (M::Macro1, pos (B), 0.3f).mod (M::Macro1, level (B), 0.2f)
        .macro (1, "SPACE").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .tags ({ "cinematic", "metallic", "deep", "long", "wavetable", "sample" });

    b.add ("Bells", "Crystal", "Thin, metallic ring-modulated chimes doubled an octave up by a sine, high-passed, into a long ping-pong echo and a large reverb. M1 metal, M2 echo, M3 space.")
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

    b.add ("Bells", "Lullaby Bell", "A small, sweet bell: a sampled music box doubled by a simple synth wave, softened by a low-pass and quick to die away. Play harder for more sparkle. M1 body, M2 room.")
        .sample (A, "Music Box")
        .wave (B, "Basic Shapes", 0.2f, 0.5f)
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 1.6f, 0.0f, 0.9f)
        .reverb (0.26f, 2.4f)
        .macro (0, "BODY").mod (M::Macro1, level (B), 0.35f)
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .tags ({ "pop", "plucky", "soft", "short", "velocity", "wavetable", "sample" });

    b.add ("Bells", "Bronze Clang", "Bright, metallic bronze bell strikes: a bell-tone wavetable with an off-ratio FM clang that dies down, each strike tuned a little differently. M1 clang, M2 bronze, M3 room.")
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

    b.add ("Bells", "Lounge Pulse", "A round, struck sine tone with a glassy layer, pulsing through a quick tremolo as it fades over a few seconds. Play harder for more ring. M1 tremolo depth, M2 tremolo speed, M3 room.")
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

    b.add ("Bells", "Ice Bells", "Bright little bells in a frozen cave: each note lands on a random overtone, with a second layer an octave up, into ping-pong echoes and reverb. M1 overtone, M2 echo, M3 space.")
        .wave (A, "Overtones", 0.3f)
        .wave (B, "Overtones", 0.55f, 0.6f).tune (B, 1)
        .mod (M::Random, pos (A), 0.25f).mod (M::Velocity, pos (B), 0.2f)
        .env (0, 0.001f, 1.2f, 0.0f, 1.2f)
        .delay (Eighth, 0.5f, 0.3f).reverb (0.42f, 6.0f, 0.9f, 0.25f)
        .macro (0, "OVERTONE").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayFb, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "cinematic", "bright", "glassy", "thin", "velocity", "wavetable" });

    b.add ("Bells", "Chime Garden", "Glass chimes: a sampled glass hit with bell tones an octave up, scattered at random in the stereo field, trailing triplet echoes into a six-second reverb. M1 scatter, M2 echo, M3 space.")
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
    b.add ("Texture", "Ocean Drift", "Sampled ocean surf rolling under a slow, wide drone of detuned sine octaves whose harmonics shift as it is held. M1 waves, M2 drone, M3 space.")
        .sample (A, "Ocean").fixedPitch (A)
        .wave (B, "Sine Octaves", 0.3f, 0.5f).unison (B, 2, 0.12f)
        .lfoHz (0, LfoShape::sine(), 0.07f, LfoMode::Free).mod (M::Lfo1, pos (B), 0.25f)
        .env (0, 1.5f, 1.0f, 1.0f, 4.0f)
        .reverb (0.4f, 6.0f, 0.9f)
        .macro (0, "WAVES").mod (M::Macro1, level (A), -0.5f)
        .macro (1, "DRONE").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "wide", "organic", "noisy", "wavetable", "sample", "unison" });

    b.add ("Texture", "Rain Room", "A rain texture: sampled rain on the window and a struck note dissolving into sparse grains, through a dotted-quarter delay into a long reverb. M1 rain, M2 grains, M3 echo, M4 space.")
        .sample (A, "Rain", 0.7f).fixedPitch (A)
        .grain (B, "Felt Piano", 0.15f, 0.3f, 6.0f, 0.7f).cloud (B, 0.3f, 0.0f, 0.0f, 1.0f)
        .env (0, 0.8f, 1.0f, 1.0f, 3.0f)
        .delay (QuarterD, 0.5f, 0.25f).reverb (0.45f, 6.0f, 0.9f)
        .macro (0, "RAIN").mod (M::Macro1, level (A), -0.6f)
        .macro (1, "GRAINS").mod (M::Macro2, oscParam (B, OscP::GrnDensity), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "lo-fi", "ambient", "organic", "noisy", "dreamy", "sample", "granular" });

    b.add ("Texture", "Wind Tunnel", "Wind whistling down a tunnel: sampled wind over a low hum of detuned resonant saw two octaves below the key, through a band-pass wandering at random. M1 whistle, M2 gusts, M3 hum, M4 space.")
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

    b.add ("Texture", "Frozen Moment", "One moment of a sampled struck note frozen in long grains and smeared into a still, dark pad, creeping slowly along the sample. M1 moves the moment, M2 grain size, M3 scatter, M4 space.")
        .grain (A, "Felt Piano", 0.08f, 0.35f, 22.0f).cloud (A, 0.12f, 0.0f, 0.02f, 0.9f)
        .lfoHz (0, LfoShape::sine(), 0.05f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.04f)
        .env (0, 0.5f, 1.0f, 1.0f, 4.0f)
        .reverb (0.5f, 9.0f, 0.95f, 0.4f)
        .macro (0, "POSITION").mod (M::Macro1, pos (A), 0.1f).mod (M::Macro1, level (A), 0.2f)   // within the sounding part, louder as it fades
        .macro (1, "SIZE").mod (M::Macro2, oscParam (A, OscP::GrnSize), 0.25f)
        .macro (2, "SCATTER").mod (M::Macro3, oscParam (A, OscP::GrnSpray), 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "evolving", "soft", "dreamy", "granular" });

    b.add ("Texture", "Granular Voices", "Two sampled choirs taken apart into grains: a dense, misty vocal layer with some grains played backwards, and a sparser \"ooh\" an octave up. M1 position, M2 scatter, M3 reverse, M4 space.")
        .grain (A, "Vocal Mist", 0.4f, 0.18f, 35.0f).cloud (A, 0.5f, 0.03f, 0.2f, 1.0f, 0.3f)
        .grain (B, "Choir Ooh", 0.3f, 0.3f, 14.0f, 0.5f).tune (B, 1).cloud (B, 0.4f, 0.0f, 0.1f, 1.0f)
        .env (0, 1.0f, 1.0f, 1.0f, 3.5f)
        .reverb (0.45f, 7.0f, 0.9f)
        .macro (0, "POSITION").mod (M::Macro1, pos (A), 0.4f).mod (M::Macro1, pos (B), 0.4f)
        .macro (1, "SCATTER").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.4f)
        .macro (2, "REVERSE").mod (M::Macro3, oscParam (A, OscP::GrnReverse), 0.7f).mod (M::Macro3, oscParam (B, OscP::GrnReverse), 1.0f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "experimental", "evolving", "eerie", "granular" });

    b.add ("Texture", "Metal Fog", "A bowed-metal texture: large, half-reversed grains over a ringing metal wave, swept by a flanger into a ten-second reverb. M1 pitch drift, M2 edge, M3 flanger, M4 space.")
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

    b.add ("Texture", "Abyss", "A very low drone, two octaves down: a drone sample, a sine and a slowly morphing wavetable under a drifting filter, with a twelve-second reverb. M1 opens it, M2 movement, M3 space.")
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

    b.add ("Texture", "Air Choir", "A bright texture of sampled air over a distant granular choir singing \"ooh\", swelling in over about a second into an eight-second reverb. M1 breath, M2 choir position, M3 space.")
        .sample (A, "Air", 0.5f)
        .grain (B, "Choir Ooh", 0.35f, 0.25f, 24.0f).cloud (B, 0.35f, 0.0f, 0.1f, 1.0f)
        .filter (0, FT::HP12, 250.0f, 0.05f)
        .env (0, 1.2f, 1.0f, 1.0f, 3.5f)
        .reverb (0.5f, 8.0f, 0.9f, 0.3f)
        .macro (0, "BREATH").mod (M::Macro1, level (A), 0.35f)
        .macro (1, "POSITION").mod (M::Macro2, pos (B), 0.5f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "airy", "soft", "dreamy", "sample", "granular" });

    b.add ("Texture", "Dust Cloud", "A plucked-grain texture: sampled kalimba and glass-hit grains, only a few at a time, around the note you hold, echoing in triplet eighths. M1 density, M2 scatter, M3 echo, M4 space.")
        .grain (A, "Kalimba", 0.05f, 0.09f, 14.0f).cloud (A, 0.15f, 0.0f, 0.0f, 1.0f)
        .grain (B, "Glass Hit", 0.02f, 0.12f, 6.0f, 0.6f).tune (B, 1).cloud (B, 0.1f, 0.0f, 0.0f, 1.0f)
        .env (0, 0.3f, 1.0f, 1.0f, 3.0f)
        .delay (EighthT, 0.55f, 0.3f).reverb (0.45f, 6.0f, 0.9f)
        .macro (0, "DENSITY").mod (M::Macro1, oscParam (A, OscP::GrnDensity), 0.3f).mod (M::Macro1, oscParam (B, OscP::GrnDensity), 0.3f)
        .macro (1, "SCATTER").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "experimental", "evolving", "organic", "granular" });

    b.add ("Texture", "Old Radio", "A buzzing chord on a worn record heard through a small speaker: sampled vinyl under a band-passed, tape-driven wave that warbles slowly in pitch. M1 warble, M2 crackle, M3 fidelity.")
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
    b.add ("Vocal", "Choir Aah", "A mixed choir singing an open \"aah\" vowel: a sampled choir with a wide synth choir behind it, swelling in and darkening as it holds. Vibrato fades in. M1 brightness, M2 chorus, M3 space.")
        .sample (A, "Choir Aah")
        .wave (B, "Choir", 0.9f, 0.35f).unison (B, 3, 0.18f)
        .env (0, 0.3f, 1.0f, 1.0f, 1.0f)
        .chorus (0.25f).reverb (0.38f, 4.5f, 0.85f)
        .macro (0, "BRIGHT").mod (M::Macro1, level (B), 0.35f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .autoVibrato (5.0f, 5.0f, 0.8f, 1.0f)
        .tags ({ "cinematic", "warm", "lush", "organic", "wavetable", "sample", "unison" });

    b.add ("Vocal", "Choir Ooh", "A dark, closed-vowel choir: a sampled \"ooh\" doubled by a quieter wavetable choir, swelling slowly into a five-second hall. M1 opens the vowel, M2 tone, M3 space.")
        .sample (A, "Choir Ooh")
        .wave (B, "Choir", 0.1f, 0.35f).unison (B, 3, 0.16f)
        .filter (0, FT::LP12, 2800.0f, 0.05f)
        .env (0, 0.4f, 1.0f, 1.0f, 1.2f)
        .reverb (0.4f, 5.0f, 0.9f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (B), 0.8f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "cinematic", "r&b", "warm", "soft", "organic", "wavetable", "sample", "unison" });

    b.add ("Vocal", "Vowel Morph", "A bright synthetic voice from a vowel wavetable, cycling through the vowels A-E-I-O-U every two bars, detuned in unison and chorused. The mod wheel steers the vowel. M1 vowel, M2 chorus, M3 space.")
        .wave (A, "Vowels", 0.5f).unison (A, 3, 0.16f)
        .lfo (0, LfoShape::triangle(), Bars2, LfoMode::Free).mod (M::Lfo1, pos (A), 0.45f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .env (0, 0.2f, 1.0f, 1.0f, 0.8f)
        .chorus (0.3f).reverb (0.3f, 3.0f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (A), -0.4f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "evolving", "digital", "mod-wheel", "wavetable", "unison" });

    b.add ("Vocal", "Formant Pad", "A synthetic choir pad: detuned saws over an octave-down saw, sung through a vowel filter drifting between vowels, fading in over a third of a second. The mod wheel picks the vowel. M1 vowel, M2 throat size, M3 space.")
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

    b.add ("Vocal", "Vocal Mist", "Bright, wordless sampled voices over a layer of air, fading in and dissolving into quarter-note ping-pong echoes and a seven-second hall. M1 breath, M2 echo, M3 space.")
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
        b.add ("Vocal", "Robot Voice", "A bright, robotic voice from a wavetable of vocoder bands, stepping through eight syllables every half bar. M1 talk speed, M2 slur, M3 crush.")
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

    b.add ("Vocal", "Yai Bass", "A talking bass an octave down, saying \"yai\" on every note: vowel wave and saw through a formant filter over a sine sub, tube-driven and dry. M1 mouth, M2 word length, M3 drive.")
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

    b.add ("Vocal", "Monks", "Low male voices chanting in a stone hall: a choir wavetable sounding an octave below the key, its vowel shifting on a ten-second cycle. Vibrato arrives slowly. M1 vowel, M2 tone, M3 space.")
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
