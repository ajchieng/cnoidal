// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Ambient": slow pads, drones, granular clouds, sampled atmospheres made to ring at
// the note, and three choirs. It is written to docs/preset-style-guide.md: every sound answers
// velocity and the mod wheel, about half answer aftertouch (two are MPE). The factory samples are
// themselves synthesised, so the ensemble samples are used here only as material for pads, named
// and described for what they become, never as strings or brass; nothing in the pack is filed as
// Strings, Brass or Keys. It also plays the Soliton Train, Phase Distortion, Even Bloom, Noise Wave
// and Overtone Singer tables, the Env 4 and key-track sources, and formant and parallel band
// filters on sampled wind.
//
// The brief, one line per sound:
//   Pads     Soliton Drift (soliton crests drifting apart and together), Hoarfrost (glass pad with
//            a high shimmer creeping in), Bowed Haze (the bowed-metal sample, a fifth, swapping
//            sides), Hollow Fog (a breathy sample blurred into grains), Ember Swell (an ensemble
//            sample filtered to a glow), Dusk Ensemble (a faded ensemble through a slow phaser),
//            Undertow (a deep drone opening and closing like a tide), Opening Sky (harmonics swept
//            in one by one), Grain Halo (grains an octave over the warm pad), Glacier (shimmer over
//            a slow odd-harmonic bloom), Weightless (drifting sines, spread wide), Held Breath
//            (dark until pressed, MPE), Long Shadows (a dark tilted spectrum breathing), Cloud
//            Chamber (glass grains, some backwards), Bending Light (phase distortion slowly
//            bending), Altitude (dark low notes, airy high ones)
//   Texture  Sea Cave (the ocean ringing in a comb at the note), Singing Wind (wind whistling in
//            tune), Dust Motes (sparse glassy grains and crackle), Deep Current (noise and a low
//            band drifting), Talking Wind (gusts through a moving formant), Ice Shelf (bowed-metal
//            grains creaking, cracking), Sleeping Giant (a slow breath an octave down), Static
//            Bloom (digital noise opening into a tone)
//   Voices   Overtone Whistle (a voice picking out its overtones, MPE), Drifting Vowels (eeh and
//            ohh choirs crossfading), Vaulted Voices (bass choir and aah choir in a vast space)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addAmbient (Bank& b)
{
    b.pack ("Ambient");

    // =========================================================================================
    // Pads
    // =========================================================================================
    b.add ("Pad", "Soliton Drift", "A pad of narrow pulses whose spacing drifts slowly at random, with a second train an octave up drifting against it under a breathing filter. Hard notes start brighter; the mod wheel speeds the drift. M1 drift, M2 width, M3 tone, M4 space.")
        .wave (A, "Soliton Train", 0.3f).unison (A, 2, 0.05f, 0.7f, 0.9f)
        .wave (B, "Soliton Train", 0.6f, 0.35f).tune (B, 1, 0, -5.0f)
        .lfoHz (0, LfoShape::sine(), 0.12f, LfoMode::Free).lfoRandom (0, true)
        .modBi (M::Lfo1, pos (A), 0.25f, M::Macro1).modBi (M::Lfo1, pos (B), -0.25f, M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LP12, 3500.0f, 0.2f, 0.0f, 0.3f)
        .lfoHz (1, LfoShape::sine(), 0.07f, LfoMode::Free).modBi (M::Lfo2, cut (0), oct (0.6f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 1.2f, 2.0f, 0.85f, 3.0f)
        .reverb (0.45f, 6.0f, 0.85f)
        .macro (0, "DRIFT", 0.7f)
        .macro (1, "WIDTH").mod (M::Macro2, detuneOf (A), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "evolving", "wide", "long", "cnoidal", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Hoarfrost", "A slow-swelling pad built on a glass sample, with a faint crackle: a thin shimmer a twelfth above creeps in over several seconds. Hard notes bring the shimmer in sooner; aftertouch and the mod wheel add more of it. M1 shimmer, M2 frost, M3 thin, M4 space.")
        .sample (A, "Glass Pad", 0.7f)
        .wave (B, "Shimmer", 0.6f, 0.0f).tune (B, 1, 7)
        .env (1, 4.0f, 1.0f, 1.0f, 3.0f).mod (M::Env2, level (B), 0.2f)
        .mod (M::Velocity, envP (1, EnvP::Attack), -0.15f)
        .mod (M::Aftertouch, level (B), 0.2f).mod (M::ModWheel, level (B), 0.2f)
        .noise (NoiseType::Crackle, 0.015f, 0.3f)
        .filter (0, FT::HP12, 200.0f, 0.05f)
        .filter (1, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.5f)
        .reverb (0.45f, 7.0f, 0.9f, 0.3f)
        .macro (0, "SHIMMER").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "FROST").mod (M::Macro2, pid::NoiseLevel, 0.06f)
        .macro (2, "THIN").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "glassy", "airy", "evolving", "long", "sample", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Bowed Haze", "A metallic pad of the bowed metal sample and a quieter copy a fifth up, slowly swapping sides under a resonant filter that wanders at random. Hard notes open it; the mod wheel makes the wandering faster. M1 fifth, M2 wander, M3 tone, M4 space.")
        .sample (A, "Bowed Metal", 0.6f)
        .sample (B, "Bowed Metal", 0.45f, 0.3f).tune (B, 0, 7)
        .lfoHz (0, LfoShape::sine(), 0.2f, LfoMode::Free).modBi (M::Lfo1, panOf (A), 0.3f).modBi (M::Lfo1, panOf (B), -0.3f)
        .filter (0, FT::LP12, 1500.0f, 0.35f, 0.0f, 0.3f)
        .lfoHz (1, LfoShape::sine(), 0.15f, LfoMode::Free).lfoRandom (1, true).modBi (M::Lfo2, cut (0), oct (1.0f), M::Macro2)
        .mod (M::ModWheel, lfoRate (1), rateX2 * 2.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 1.5f, 2.0f, 0.85f, 3.0f)
        .reverb (0.45f, 6.0f, 0.85f)
        .macro (0, "FIFTH").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "WANDER", 0.6f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "eerie", "metallic", "evolving", "wide", "cinematic", "long", "sample", "velocity", "mod-wheel" });

    b.add ("Pad", "Hollow Fog", "A hollow granular pad like fog: a sample blurred into drifting, overlapping grains, over a triangle that carries the note. Hard notes thicken the fog; the mod wheel scatters the grains further; aftertouch brightens it. M1 scatter, M2 grain size, M3 tone, M4 space.")
        .grain (A, "Hollow Reed", 0.3f, 0.15f, 18.0f, 0.9f).cloud (A, 0.4f, 0.0f, 0.1f, 0.9f)
        .wave (B, "Triangle", 0.0f, 0.3f)
        .mod (M::Velocity, oscParam (A, OscP::GrnDensity), 0.2f)
        .mod (M::ModWheel, oscParam (A, OscP::GrnSpray), 0.4f)
        .filter (0, FT::LP12, 2000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .env (0, 0.8f, 2.0f, 0.9f, 3.0f)
        .reverb (0.45f, 5.5f, 0.85f)
        .macro (0, "SCATTER").mod (M::Macro1, oscParam (A, OscP::GrnSpray), 0.3f)
        .macro (1, "GRAIN").mod (M::Macro2, oscParam (A, OscP::GrnSize), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "soft", "airy", "hollow", "granular", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Ember Swell", "A slow swell that glows rather than speaks: a brass ensemble sample filtered far down, with tube saturation and a sine an octave below. Hard notes and aftertouch let more of it through; the mod wheel slows the swell. M1 glow, M2 warmth, M3 sub, M4 space.")
        .sample (A, "Brass Ensemble", 0.8f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, -1)
        .filter (0, FT::LP24, 700.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 2.0f, 1.0f, 0.7f, 2.0f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.8f)).mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Attack), 0.3f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .env (0, 1.5f, 2.0f, 0.85f, 3.0f)
        .reverb (0.4f, 5.0f, 0.8f)
        .macro (0, "GLOW").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WARMTH").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "SUB").mod (M::Macro3, level (B), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "cinematic", "warm", "dark", "soft", "long", "sample", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Dusk Wash", "A sampled string-machine pad, many voices thick, through a slowly sweeping phaser and a low-pass, with a quiet octave above fading in late. Hard notes open the filter; the mod wheel deepens the phaser. M1 phase, M2 octave, M3 tone, M4 space.")
        .sample (A, "Analog Strings", 0.8f)
        .sample (B, "Analog Strings", 0.0f, 0.2f).tune (B, 1)
        .env (1, 3.0f, 1.0f, 1.0f, 2.5f).mod (M::Env2, level (B), 0.3f)
        .filter (0, FT::LP12, 2200.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .phaser (0.45f, 0.08f, 0.6f, 700.0f, 0.5f, 0.6f)
        .mod (M::ModWheel, pid::PhaserDepth, 0.3f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.0f)
        .reverb (0.4f, 5.0f, 0.8f)
        .macro (0, "PHASE").mod (M::Macro1, pid::PhaserMix, 0.4f)
        .macro (1, "OCTAVE").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "vintage", "lush", "warm", "long", "sample", "velocity", "mod-wheel" });

    b.add ("Pad", "Undertow", "A deep, slow pull under everything: the drone sample with a sine sub, its low-pass opening and closing like a tide over about twelve seconds. Hard notes start it more open; the mod wheel quickens the tide. M1 tide, M2 sub, M3 tone, M4 space.")
        .sample (A, "Deep Drone", 0.8f)
        .sub (SubShape::Sine, -1, 0.35f)
        .filter (0, FT::LP24, 600.0f, 0.15f, 0.0f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.08f, LfoMode::Trigger).modBi (M::Lfo1, cut (0), oct (1.5f), M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 2.0f, 2.0f, 0.9f, 4.0f)
        .reverb (0.35f, 6.0f, 0.9f)
        .macro (0, "TIDE", 0.7f)
        .macro (1, "SUB").mod (M::Macro2, pid::SubLevel, 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "cinematic", "dark", "deep", "evolving", "sub", "long", "sample", "velocity", "mod-wheel" });

    b.add ("Pad", "Opening Sky", "A pad like the sky clearing: a saw's harmonics enter one by one over about five seconds, turning a dull hum into a wide chord. Hard notes start further along; the mod wheel holds it open; aftertouch pushes it brighter. M1 speed, M2 width, M3 tone, M4 space.")
        .wave (A, "Harmonic Sweep", 0.0f).unison (A, 4, 0.12f, 0.7f, 0.9f)
        .env (1, 5.0f, 2.0f, 1.0f, 3.0f).mod (M::Env2, pos (A), 0.8f)
        .mod (M::Velocity, pos (A), 0.15f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .filter (0, FT::LP12, 6000.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 1.0f, 2.0f, 0.9f, 3.5f)
        .reverb (0.4f, 5.5f, 0.85f)
        .macro (0, "SPEED").mod (M::Macro1, envP (1, EnvP::Attack), -0.3f)
        .macro (1, "WIDTH").mod (M::Macro2, detuneOf (A), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "cinematic", "bright", "evolving", "wide", "long", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Grain Halo", "A sampled pad with a granular halo: the same sample an octave up, broken into scattered, overlapping grains that hover above the held chord. Hard notes thicken the halo; aftertouch scatters it wider; the mod wheel spreads the grains in pitch. M1 halo, M2 density, M3 tone, M4 space.")
        .sample (A, "Warm Pad", 0.6f)
        .grain (B, "Warm Pad", 0.4f, 0.2f, 16.0f, 0.5f).cloud (B, 0.5f, 0.0f, 0.05f, 0.8f).tune (B, 1)
        .mod (M::Velocity, oscParam (B, OscP::GrnDensity), 0.2f)
        .mod (M::Aftertouch, oscParam (B, OscP::GrnSpray), 0.3f)
        .mod (M::ModWheel, oscParam (B, OscP::GrnPitchRand), 0.3f)
        .filter (0, FT::LP12, 4500.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.5f)
        .reverb (0.5f, 7.0f, 0.9f)
        .macro (0, "HALO").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "DENSITY").mod (M::Macro2, oscParam (B, OscP::GrnDensity), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "lush", "warm", "airy", "long", "sample", "granular", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Glacier", "The shimmer sample, its fifths and thirds ringing above, over an odd-harmonic pad blooming across five seconds, smeared by a spectral blur into a frozen reverb. Hard notes bloom further; the mod wheel slows the bloom. M1 bloom, M2 shimmer, M3 tone, M4 space.")
        .sample (A, "Shimmer", 0.6f)
        .wave (B, "Odd Bloom", 0.1f, 0.5f)
        .env (1, 5.0f, 2.0f, 1.0f, 4.0f).mod (M::Env2, pos (B), 0.5f)
        .mod (M::Velocity, pos (B), 0.2f)
        .mod (M::ModWheel, envP (1, EnvP::Attack), 0.3f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 2.0f, 2.0f, 0.9f, 5.0f)
        .spectral (0.6f, 0.35f, -0.3f)
        .reverb (0.5f, 9.0f, 0.9f, 0.7f)
        .macro (0, "BLOOM").mod (M::Macro1, pos (B), 0.3f)
        .macro (1, "SHIMMER").mod (M::Macro2, level (A), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "cinematic", "dark", "evolving", "long", "sample", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Weightless", "A weightless pad of sines: a sine and its octaves drifting out of tune, spread wide with a breath of air, fading in slowly. Hard notes add the octaves; aftertouch adds a slow vibrato; the mod wheel spreads it wider. M1 drift, M2 octaves, M3 air, M4 space.")
        .wave (A, "Sine", 0.0f, 0.6f).unison (A, 3, 0.06f, 0.7f, 0.9f)
        .wave (B, "Sine Octaves", 0.4f, 0.35f).unison (B, 2, 0.08f, 0.7f, 1.0f)
        .mod (M::Velocity, level (B), 0.2f)
        .lfoHz (0, LfoShape::sine(), 4.5f, LfoMode::Trigger)
        .mod (M::Lfo1, fine (A), ct (15.0f), M::Aftertouch).mod (M::Lfo1, fine (B), ct (15.0f), M::Aftertouch)
        .noise (NoiseType::Pink, 0.02f, 0.4f)
        .hyper (0.35f, 0.2f, 4, 0.5f, 0.3f)
        .mod (M::ModWheel, pid::HyperDetune, 0.3f)
        .env (0, 1.5f, 2.0f, 0.95f, 4.0f)
        .reverb (0.45f, 6.0f, 0.85f)
        .macro (0, "DRIFT").mod (M::Macro1, detuneOf (A), 0.3f).mod (M::Macro1, detuneOf (B), 0.3f)
        .macro (1, "OCTAVES").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "AIR").mod (M::Macro3, pid::NoiseLevel, 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "soft", "airy", "wide", "smooth", "long", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Held Breath", "A pad you play by pressing: it sits closed and still until pressure opens it, a formant tone and a pulse breathing through a band filter. MPE: each note opens on its own as you press, and sliding up the key moves its vowel. On an ordinary keyboard aftertouch opens it and the mod wheel moves the vowel. Hard notes start a little open. M1 open, M2 vowel, M3 breath, M4 space.")
        .wave (A, "Dual Formant", 0.3f).unison (A, 2, 0.08f, 0.7f, 0.8f)
        .wave (B, "Pulse Width", 0.5f, 0.4f)
        .set (pid::MpeOn, 1.0f)
        .filter (0, FT::BP12, 600.0f, 0.3f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (2.0f))
        .mod (M::Slide, pos (A), 0.5f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .noise (NoiseType::Pink, 0.04f, 0.0f)
        .env (0, 0.4f, 1.5f, 0.85f, 2.5f)
        .reverb (0.4f, 5.0f, 0.8f)
        .macro (0, "OPEN").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "VOWEL").mod (M::Macro2, pos (A), 0.4f)
        .macro (2, "BREATH").mod (M::Macro3, pid::NoiseLevel, 0.08f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "dark", "evolving", "soft", "unison", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity" });

    b.add ("Pad", "Long Shadows", "A dark pad tilted toward its lower harmonics, with a triangle an octave down and a low-pass breathing in and out over about sixteen seconds. Hard notes and aftertouch lighten it; the mod wheel tilts it brighter. M1 breath, M2 width, M3 tone, M4 space.")
        .wave (A, "Spectral Tilt", 0.35f).unison (A, 3, 0.1f, 0.7f, 0.85f)
        .wave (B, "Triangle", 0.0f, 0.2f).tune (B, -1)
        .filter (0, FT::LP24, 1400.0f, 0.15f, 0.0f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.06f, LfoMode::Trigger).lfoPhase (0, 0.75f).modBi (M::Lfo1, cut (0), oct (1.0f), M::Macro1)
        .mod (M::Velocity, cut (0), oct (0.6f)).mod (M::Aftertouch, cut (0), oct (1.2f))
        .mod (M::ModWheel, pos (A), 0.5f)
        .env (0, 1.5f, 2.0f, 0.9f, 4.0f)
        .reverb (0.45f, 7.0f, 0.9f, 0.6f)
        .macro (0, "BREATH", 0.7f)
        .macro (1, "WIDTH").mod (M::Macro2, detuneOf (A), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "cinematic", "dark", "deep", "long", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Cloud Chamber", "A granular pad: the glass sample scattered in small grains, some played backwards, so it glitters and never repeats, over a faint sine. Hard notes thicken the cloud; the mod wheel turns more grains around. M1 reverse, M2 drift, M3 tone, M4 space.")
        .grain (A, "Glass Pad", 0.3f, 0.09f, 24.0f, 0.9f).cloud (A, 0.6f, 0.0f, 0.15f, 1.0f, 0.4f)
        .wave (B, "Sine", 0.0f, 0.25f)
        .mod (M::Velocity, oscParam (A, OscP::GrnDensity), 0.25f)
        .mod (M::ModWheel, oscParam (A, OscP::GrnReverse), 0.4f)
        .filter (0, FT::LP12, 6000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.8f, 2.0f, 0.9f, 3.5f)
        .reverb (0.5f, 6.5f, 0.85f)
        .macro (0, "REVERSE").mod (M::Macro1, oscParam (A, OscP::GrnReverse), 0.4f)
        .macro (1, "DRIFT").mod (M::Macro2, oscParam (A, OscP::GrnSpeed), 0.2f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "glassy", "glitchy", "evolving", "wide", "long", "granular", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Bending Light", "A phase-distortion pad: its round wave slowly bends to buzzy and back over about ten seconds, while a copy an octave up bends the other way. Hard notes bend it further; the mod wheel quickens the bending. M1 bend, M2 speed, M3 tone, M4 space.")
        .wave (A, "Phase Distortion", 0.4f).unison (A, 2, 0.1f, 0.7f, 0.9f)
        .wave (B, "Phase Distortion", 0.5f, 0.45f).tune (B, 1, 0, 3.0f)
        .lfoHz (0, LfoShape::triangle(), 0.1f, LfoMode::Trigger)
        .modBi (M::Lfo1, pos (A), 0.25f).modBi (M::Lfo1, pos (B), -0.25f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.0f)
        .chorus (0.3f).reverb (0.4f, 5.0f, 0.8f)
        .macro (0, "BEND").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "soft", "evolving", "digital", "long", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Altitude", "A pad that changes with pitch: the key you play moves its wave and breath, dark and round in the bass, turning to air up top. Every note slowly brightens as it is held. Hard notes open the filter; the mod wheel blooms the wave further. M1 air, M2 rise, M3 tone, M4 space.")
        .wave (A, "Even Bloom", 0.2f).unison (A, 3, 0.1f, 0.7f, 0.85f)
        .mod (M::KeyTrack, pos (A), 0.5f)
        .noise (NoiseType::Pink, 0.0f, 0.5f)
        .mod (M::KeyTrack, pid::NoiseLevel, 0.08f)
        .filter (0, FT::LP12, 1500.0f, 0.1f, 0.0f, 0.6f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (3, 4.0f, 1.0f, 1.0f, 2.0f).mod (M::Env4, cut (0), oct (1.0f))
        .mod (M::ModWheel, pos (A), 0.3f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.0f)
        .reverb (0.45f, 6.0f, 0.85f)
        .macro (0, "AIR").mod (M::Macro1, pid::NoiseLevel, 0.08f)
        .macro (1, "RISE").mod (M::Macro2, envP (3, EnvP::Attack), -0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "airy", "evolving", "smooth", "long", "unison", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Texture
    // =========================================================================================
    b.add ("Texture", "Sea Cave", "An ocean texture in a cave: a sea sample ringing in a comb filter set to the held key, so the surf faintly sings that note. Hard notes ring the cave more; the mod wheel and aftertouch make it ring longer. M1 ring, M2 sea, M3 tone, M4 space.")
        .sample (A, "Ocean", 0.9f).fixedPitch (A)
        .sample (B, "Ocean", 0.3f, 0.5f).fixedPitch (B).direct (B)
        .filter (0, FT::CombPlus, 261.63f, 0.88f, 0.0f, 1.0f).morph (0, 0.3f)
        .filter (1, FT::LP12, 5000.0f, 0.05f)
        .mod (M::Velocity, reso (0), 0.05f)
        .mod (M::ModWheel, reso (0), 0.08f).mod (M::Aftertouch, reso (0), 0.06f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.0f)
        .reverb (0.4f, 5.0f, 0.85f)
        .macro (0, "RING").mod (M::Macro1, morphOf (0), -0.3f)
        .macro (1, "SEA").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (1), oct (1.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "organic", "evolving", "cinematic", "sample", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Texture", "Singing Wind", "Wind across an open bottle: a wind sample through two narrow band-passes tuned to the note and its octave, so the gusts whistle in tune. Hard notes whistle louder; aftertouch narrows the bands to a purer whistle; the mod wheel lets more raw wind through. M1 whistle, M2 wind, M3 upper, M4 space.")
        .sample (A, "Wind", 0.8f).fixedPitch (A).toFilter2 (A, 0.1f)   // a tenth to the octave band (the wind is ~14 dB louder there); room for velocity
        .sample (B, "Wind Gusts", 0.15f).fixedPitch (B).direct (B)
        .filter (0, FT::BP24, 261.63f, 0.85f, 0.0f, 1.0f)
        .filter (1, FT::BP24, 523.25f, 0.85f, 0.0f, 1.0f)
        .parallel()
        .mod (M::Aftertouch, reso (0), 0.1f).mod (M::Aftertouch, reso (1), 0.1f)
        .mod (M::Velocity, level (A), 0.2f)
        .mod (M::ModWheel, level (B), 0.3f)
        .env (0, 0.8f, 2.0f, 0.9f, 3.0f)
        .reverb (0.4f, 5.0f, 0.85f)
        .macro (0, "WHISTLE").mod (M::Macro1, reso (0), 0.1f).mod (M::Macro1, reso (1), 0.1f)
        .macro (1, "WIND").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "UPPER").mod (M::Macro3, cut (1), oct (1.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "airy", "eerie", "parallel-filter", "sample", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Texture", "Dust Motes", "A sparse texture of tiny glass grains, scattered and drifting over a barely-there sine, both an octave up, with faint crackle and a dotted-quarter ping-pong delay. Hard notes stir more motes; the mod wheel lets them drift an octave lower. M1 motes, M2 crackle, M3 hum, M4 space.")
        .grain (A, "Glass Hit", 0.1f, 0.03f, 6.0f, 1.0f).cloud (A, 0.9f, 0.2f, 0.3f, 1.0f).tune (A, 1)
        .noise (NoiseType::Crackle, 0.04f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.2f).tune (B, 1)
        .mod (M::Velocity, oscParam (A, OscP::GrnDensity), 0.2f)
        .mod (M::ModWheel, pitch (A), -st (12.0f))
        .env (0, 0.5f, 2.0f, 0.9f, 3.0f)
        .delay (QuarterD, 0.4f, 0.25f).reverb (0.5f, 6.0f, 0.85f)
        .macro (0, "MOTES").mod (M::Macro1, oscParam (A, OscP::GrnDensity), 0.3f)
        .macro (1, "CRACKLE").mod (M::Macro2, pid::NoiseLevel, 0.06f)
        .macro (2, "HUM").mod (M::Macro3, level (B), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "airy", "glassy", "noisy", "wide", "granular", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Deep Current", "A low, rumbling noise texture: pitched noise an octave down and brown noise in a low band that drifts at random, over a sine sub. Hard notes stir it up; the mod wheel speeds the current. M1 current, M2 rumble, M3 tone, M4 space.")
        .wave (A, "Noise Wave", 0.3f, 0.7f).tune (A, -1)
        .noise (NoiseType::Brown, 0.25f, -0.5f)
        .filter (0, FT::BP12, 300.0f, 0.3f, 0.0f, 0.5f)
        .lfoHz (0, LfoShape::sine(), 0.2f, LfoMode::Trigger).lfoRandom (0, true).lfoSmooth (0, 0.6f)
        .modBi (M::Lfo1, cut (0), oct (1.2f), M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .sub (SubShape::Sine, -1, 0.2f)
        .env (0, 1.5f, 2.0f, 0.9f, 4.0f)
        .reverb (0.4f, 6.0f, 0.9f)
        .macro (0, "CURRENT", 0.7f)
        .macro (1, "RUMBLE").mod (M::Macro2, pid::SubLevel, 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "cinematic", "dark", "deep", "noisy", "sub", "long", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Talking Wind", "Gusts that almost speak: a wind-gusts sample through a formant filter, its vowel drifting at random, with a faint voiced tone at the note following it. Hard notes shift the vowels higher; the mod wheel makes the wind talk faster. M1 speak, M2 voice, M3 shift, M4 space.")
        .sample (A, "Wind Gusts", 0.9f).fixedPitch (A)
        .wave (B, "Vowels", 0.4f, 0.15f)
        .filter (0, FT::Formant, 1000.0f, 0.5f, 0.0f, 0.0f).morph (0, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.15f, LfoMode::Trigger).lfoRandom (0, true)
        .modBi (M::Lfo1, morphOf (0), 0.4f, M::Macro1).modBi (M::Lfo1, pos (B), 0.3f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .env (0, 1.0f, 2.0f, 0.9f, 3.0f)
        .reverb (0.45f, 5.0f, 0.85f)
        .macro (0, "SPEAK", 0.7f)
        .macro (1, "VOICE").mod (M::Macro2, level (B), 0.2f)
        .macro (2, "SHIFT").mod (M::Macro3, cut (0), oct (1.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "eerie", "airy", "evolving", "sample", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Ice Shelf", "A metallic, granular ice-shelf texture: the bowed-metal sample an octave down in slow grains that creak and bend in pitch, with sharp cracks of crackle. Hard notes creak more often; the mod wheel adds more cracks; aftertouch bends the creaks further. M1 creak, M2 crack, M3 tone, M4 space.")
        .grain (A, "Bowed Metal", 0.5f, 0.3f, 8.0f, 0.9f).cloud (A, 0.6f, 0.1f, 0.05f, 1.0f).tune (A, -1)
        .noise (NoiseType::Crackle, 0.05f, -0.3f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, oscParam (A, OscP::GrnDensity), 0.2f)
        .mod (M::ModWheel, pid::NoiseLevel, 0.08f)
        .mod (M::Aftertouch, oscParam (A, OscP::GrnPitchRand), 0.3f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.5f)
        .reverb (0.45f, 6.0f, 0.85f)
        .macro (0, "CREAK").mod (M::Macro1, oscParam (A, OscP::GrnPitchRand), 0.3f)
        .macro (1, "CRACK").mod (M::Macro2, pid::NoiseLevel, 0.08f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "cinematic", "eerie", "metallic", "long", "granular", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Texture", "Sleeping Giant", "A slow breathing texture: a low-passed breath sample over a faint hum on the note, opening to \"ah\" and closing every five seconds. Hard notes breathe louder; the mod wheel opens the hum. M1 hum, M2 breath, M3 tone, M4 space.")
        .sample (A, "Breath", 0.8f).fixedPitch (A)                      // room for velocity to raise it
        .wave (B, "Hum to Ah", 0.2f, 0.25f)
        .lfoHz (0, LfoShape::sine(), 0.2f, LfoMode::Trigger).modBi (M::Lfo1, pos (B), 0.2f)
        .mod (M::ModWheel, pos (B), 0.4f)
        .mod (M::Velocity, level (A), 0.2f)
        .filter (0, FT::LP12, 1200.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.0f)
        .reverb (0.45f, 6.0f, 0.9f)
        .macro (0, "HUM").mod (M::Macro1, level (B), 0.25f)
        .macro (1, "BREATH").mod (M::Macro2, level (A), -0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "dark", "organic", "soft", "cinematic", "eerie", "sample", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Static Bloom", "Radio static opening into a tone: digital noise and a bit-crushed wave through a band filter sweeping up and back down over about fourteen seconds. Hard notes open it further; the mod wheel lets the tone through the static. M1 sweep, M2 crush, M3 tone, M4 space.")
        .noise (NoiseType::Digital, 0.4f, 0.0f)
        .wave (A, "Bit Crush", 0.3f, 0.3f)
        .filter (0, FT::BP12, 800.0f, 0.5f, 0.0f, 0.6f)
        .lfoHz (0, LfoShape::triangle(), 0.07f, LfoMode::Trigger).modBi (M::Lfo1, cut (0), oct (2.0f), M::Macro1)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::ModWheel, level (A), 0.4f)
        .dist (DistType::Bitcrush, 0.3f, 0.5f)
        .env (0, 0.8f, 2.0f, 0.9f, 3.0f)
        .reverb (0.4f, 4.5f, 0.8f)
        .macro (0, "SWEEP", 0.7f)
        .macro (1, "CRUSH").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "TONE").mod (M::Macro3, level (A), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "experimental", "noisy", "digital", "glitchy", "gritty", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Voices
    // =========================================================================================
    b.add ("Vocal", "Overtone Whistle", "A held voice that whistles its own overtones, its formant slowly wandering across the harmonics over a plain sine. MPE: sliding up the key moves to higher overtones and pressing brightens it. On an ordinary keyboard the mod wheel moves the overtones and aftertouch brightens it. Hard notes are brighter. M1 drift, M2 body, M3 tone, M4 space.")
        .wave (A, "Overtone Singer", 0.2f)
        .wave (B, "Sine", 0.0f, 0.3f)
        .set (pid::MpeOn, 1.0f)
        .lfoHz (0, LfoShape::sine(), 0.1f, LfoMode::Trigger).lfoRandom (0, true)
        .modBi (M::Lfo1, pos (A), 0.2f, M::Macro1)
        .mod (M::Slide, pos (A), 0.5f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .env (0, 0.6f, 1.5f, 0.9f, 2.5f)
        .reverb (0.4f, 5.0f, 0.85f)
        .macro (0, "DRIFT", 0.6f)
        .macro (1, "BODY").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "eerie", "evolving", "cinematic", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity" });

    b.add ("Vocal", "Drifting Vowels", "A sampled choir that slowly changes its vowel, \"eeh\" and \"ohh\" voices crossfading back and forth over about eight seconds. Hard notes bring the choir in brighter; aftertouch leans it toward the brighter eeh; the mod wheel drifts faster. M1 drift, M2 ohh, M3 tone, M4 space.")
        .sample (A, "Choir Eeh", 0.6f)
        .sample (B, "Choir Ohh", 0.6f)
        .lfoHz (0, LfoShape::sine(), 0.12f, LfoMode::Trigger)
        .modBi (M::Lfo1, level (A), 0.5f, M::Macro1).modBi (M::Lfo1, level (B), -0.5f, M::Macro1)
        .mod (M::Aftertouch, level (A), 0.3f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LP12, 3000.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.8f, 2.0f, 0.9f, 3.0f)
        .chorus (0.25f).reverb (0.45f, 6.0f, 0.85f)
        .macro (0, "DRIFT", 0.8f)
        .macro (1, "OHH").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "lush", "soft", "evolving", "long", "sample", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Vocal", "Vaulted Voices", "Voices under a stone vault: a sampled bass choir an octave down with an \"aah\" choir at pitch, arriving late into an eight-second reverb. Hard notes bring the upper voices forward; the mod wheel makes the vault bigger; aftertouch swells the voices. M1 upper, M2 low, M3 tone, M4 vault.")
        .sample (A, "Bass Choir", 0.7f).tune (A, -1)
        .sample (B, "Choir Aah", 0.35f)
        .mod (M::Velocity, level (B), 0.25f)
        .mod (M::ModWheel, pid::ReverbSize, 0.3f)
        .amp (0.8f).modUni (M::Aftertouch, pid::AmpLevel, 0.2f)        // room for pressure to swell it
        .filter (0, FT::LP12, 2500.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 1.0f, 2.0f, 0.9f, 3.5f)
        .reverb (0.55f, 8.0f, 0.95f, 0.6f)
        .reverbTone (100.0f, 5000.0f, 80.0f, 0.3f)
        .macro (0, "UPPER").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "LOW").mod (M::Macro2, level (A), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "VAULT").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "cinematic", "dark", "lush", "long", "sample", "velocity", "mod-wheel", "aftertouch" });
}

} // namespace cnoidal::bank
