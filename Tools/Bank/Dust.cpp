// Factory pack "Dust": lo-fi and hip-hop chords, warbling pads, plucks, two sampled keyboards,
// vinyl and tape beds, two round basses and a hazy lead. It is written to
// docs/preset-style-guide.md: every sound answers velocity and the mod wheel, about a third answer
// aftertouch (one is MPE), and the only sounds filed as Keys are built on the Felt Piano and Music
// Box samples. Tape here is imitated with slow random pitch drift (wow), a faster flutter, the
// Tape and Downsample stages and noise. It also plays parts of the engine no sound used yet: the
// Sample Hold and Impulse tables.
//
// The brief, one line per sound:
//   Chords   Tape Chords (a round pulse and octave sines on drifting tape), Twelve Bit Chords (a
//            crunchy old sampler), Next Door Chords (heard through a wall), Wonky Chords (each
//            voice lurches off pitch), Boom Bap Stab (a short, saturated stab with a swung echo),
//            Stepped Chords (a sine made of steps), Late Night Chords (soft triangles, a slow
//            tremolo)
//   Pads     Seasick Pad (a deep, slow wow), Cassette Haze (hiss, saturation and dropouts), Rainy
//            Window (a soft pad with rain behind it), Crumbling Pad (a sine crushed into steps as
//            it holds), Wilting Pad (the pitch sinks a little over each chord)
//   Voices   Faded Voices (the ooh choir, faded and wobbling)
//   Plucks   Thumb Pluck (dark and muted), Tape Kalimba (the kalimba on worn tape), Slowing Pluck
//            (slows to a stop as it dies), Warped Pluck (every note lands somewhere else on a
//            warped record), Soft Ping (a sine with a tiny click)
//   Keys     Worn Felt Piano (the felt piano with crackle and wow), Tape Music Box (the music box,
//            warbling and crunched)
//   Texture  Needle Drop (crackle and a run-out groove ticking once a turn), Rooftop Night (insects
//            and a distant chord), Ghost Tape (hiss whistling at the held note), Murmur Bed
//            (whispers scattered like distant talk)
//   Bass     Boom Bap Bass (round, short, saturated), Mellow Low (a soft triangle)
//   Lead     Hazy Lead (a soft lead on drifting tape, MPE)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addDust (Bank& b)
{
    b.pack ("Dust");

    // =========================================================================================
    // Chords
    // =========================================================================================
    b.add ("Chords", "Tape Chords", "Soft chords on worn tape: a round pulse and octave sines, drifting slowly in pitch, a little saturation and hiss. Hard notes open the filter; the mod wheel adds a faster flutter. M1 wobble, M2 hiss, M3 tone, M4 space.")
        .wave (A, "Gauss Pulse", 0.4f)
        .wave (B, "Sine Octaves", 0.3f, 0.5f)
        .lfoHz (0, LfoShape::sine(), 0.55f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (12.0f), M::Macro1).mod (M::Lfo1, fine (B), ct (12.0f), M::Macro1)
        .lfoHz (1, LfoShape::sine(), 6.5f, LfoMode::Free)
        .mod (M::Lfo2, fine (A), ct (4.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (4.0f), M::ModWheel)
        .noise (NoiseType::White, 0.03f, -0.3f)
        .filter (0, FT::LP12, 2000.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.003f, 0.6f, 0.3f, 0.4f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tape, 0.35f, 0.7f, 0.6f)
        .env (0, 0.005f, 1.2f, 0.6f, 0.5f)
        .reverb (0.2f, 2.0f)
        .macro (0, "WOBBLE", 0.6f)
        .macro (1, "HISS").mod (M::Macro2, pid::NoiseLevel, 0.1f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "hip-hop", "warm", "vintage", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Twelve Bit Chords", "Chords from a crunchy old sampler: saws and a triangle an octave up, sample-rate reduced so they alias, then filtered. Hard notes open them; the mod wheel crunches them further. M1 crunch, M2 cutoff, M3 length, M4 room.")
        .wave (A, "Analog Saw", 0.5f).unison (A, 2, 0.08f, 0.7f, 0.6f)
        .wave (B, "Triangle", 0.0f, 0.4f).tune (B, 1)
        .filter (0, FT::LP24, 2500.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Downsample, 0.5f, 1.0f, 0.6f)
        .mod (M::ModWheel, pid::DistDrive, 0.3f)
        .fxFilter (FT::LP12, 5000.0f, 0.1f)
        .env (0, 0.003f, 0.8f, 0.5f, 0.3f)
        .reverb (0.15f, 1.2f, 0.4f)
        .macro (0, "CRUNCH").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "lo-fi", "gritty", "digital", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Next Door Chords", "Chords heard through the wall from the flat next door: full saws, almost all their top taken away, in a small room. Aftertouch and the mod wheel open the door; hard notes leak a little more through. M1 door, M2 room, M3 detune, M4 bass.")
        .wave (A, "Saw").unison (A, 3, 0.15f, 0.7f, 0.7f)
        .wave (B, "Square", 0.0f, 0.4f).tune (B, -1)
        .filter (0, FT::LP24, 380.0f, 0.15f, 0.0f, 0.2f)
        .mod (M::Aftertouch, cut (0), oct (2.5f))
        .mod (M::ModWheel, cut (0), oct (3.0f))
        .mod (M::Velocity, cut (0), oct (0.5f))
        .env (0, 0.01f, 1.0f, 0.8f, 0.4f)
        .eq (3.0f, -2.0f, -6.0f)
        .reverb (0.35f, 1.2f, 0.3f)
        .macro (0, "DOOR").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbMix, 0.3f)
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "BASS").mod (M::Macro4, pid::EqLowGain, 0.2f)
        .tags ({ "lo-fi", "dark", "soft", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Wonky Chords", "Wonky hip-hop chords: every voice lurches a little off pitch and back, each on its own, so the chord never quite sits. The mod wheel makes them lurch more often; hard notes open the filter. M1 wonk, M2 cutoff, M3 length, M4 space.")
        .wave (A, "Triangle", 0.0f, 0.8f)
        .wave (B, "Square", 0.0f, 0.35f).tune (B, 0, 0, 4.0f)
        .lfoHz (0, LfoShape::sine(), 1.5f, LfoMode::Trigger).lfoRandom (0, false).lfoSmooth (0, 0.4f)
        .mod (M::Lfo1, fine (A), ct (30.0f), M::Macro1).mod (M::Lfo1, fine (B), ct (30.0f), M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LP12, 1800.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.003f, 0.5f, 0.3f, 0.3f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tape, 0.2f, 0.5f)
        .env (0, 0.004f, 0.9f, 0.5f, 0.4f)
        .chorus (0.2f, 0.5f, 0.3f).reverb (0.2f, 2.0f)
        .macro (0, "WONK", 0.6f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "hip-hop", "lo-fi", "experimental", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Boom Bap Stab", "A short hip-hop chord stab as if lifted from an old record: saws and a square, saturated on tape, low-passed, with a swung echo. Hard notes open it; the mod wheel lets it ring longer. M1 cutoff, M2 drive, M3 length, M4 echo.")
        .wave (A, "Analog Saw", 0.4f).unison (A, 2, 0.08f, 0.7f, 0.6f)
        .wave (B, "Analog Square", 0.5f, 0.5f)
        .filter (0, FT::LP24, 1400.0f, 0.2f, 0.0f, 0.3f)
        .env (1, 0.0f, 0.15f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tape, 0.5f, 0.8f, 0.6f)
        .env (0, 0.001f, 0.35f, 0.0f, 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .delay (EighthD, 0.3f, 0.2f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "hip-hop", "punchy", "short", "analog", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Stepped Chords", "Chords from a sine built out of steps, so it has a soft digital grain, with a plain sine under it for body. Hard notes and the mod wheel use fewer, coarser steps. M1 steps, M2 body, M3 tone, M4 space.")
        .wave (A, "Sample Hold", 0.3f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .wave (B, "Sine", 0.0f, 0.4f)
        .filter (0, FT::LP12, 3500.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.005f, 1.0f, 0.6f, 0.4f)
        .chorus (0.25f, 0.5f, 0.3f).reverb (0.2f, 2.0f)
        .macro (0, "STEPS").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "BODY").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "digital", "glitchy", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Late Night Chords", "Soft, late-night chords: triangles with a faint saw edge, a slow tremolo and a long room. Aftertouch opens them, the mod wheel speeds the tremolo, hard notes are a little brighter. M1 cutoff, M2 tremolo, M3 length, M4 space.")
        .wave (A, "Triangle", 0.0f, 0.8f)
        .wave (B, "Tri to Saw", 0.25f, 0.4f).tune (B, 0, 0, 4.0f)
        .lfoHz (0, LfoShape::sine(), 3.2f, LfoMode::Free)
        .amp (0.85f).modBi (M::Lfo1, pid::AmpLevel, 0.15f, M::Macro2)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 1.5f)
        .filter (0, FT::LP12, 1600.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.2f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.01f, 1.5f, 0.7f, 0.8f)
        .chorus (0.2f, 0.4f, 0.3f).reverb (0.35f, 4.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "TREMOLO", 0.5f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "lo-fi", "downtempo", "soft", "warm", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Pads
    // =========================================================================================
    b.add ("Pad", "Seasick Pad", "A pad on a tape that has been left in the sun: detuned triangles and a saw swaying a third of a semitone up and down, slowly. The mod wheel speeds the sway; aftertouch and hard notes open it. M1 sway, M2 speed, M3 cutoff, M4 space.")
        .wave (A, "Triangle").unison (A, 4, 0.15f, 0.7f, 0.6f)
        .wave (B, "Analog Saw", 0.5f, 0.35f)
        .lfoHz (0, LfoShape::sine(), 0.3f, LfoMode::Free)
        .mod (M::Lfo1, fine (A), ct (30.0f), M::Macro1).mod (M::Lfo1, fine (B), ct (30.0f), M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LP12, 1400.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.2f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .dist (DistType::Tape, 0.25f, 0.6f)
        .env (0, 0.6f, 1.0f, 0.9f, 1.5f)
        .reverb (0.4f, 4.5f)
        .macro (0, "SWAY", 0.5f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "lo-fi", "dreamy", "detuned", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Cassette Haze", "A pad from a worn cassette: saws and octave sines saturated on tape, under hiss, with the odd dropout and a slow drift of pitch. The mod wheel opens it, aftertouch brings up the hiss, hard notes start brighter. M1 cutoff, M2 hiss, M3 dropouts, M4 space.")
        .wave (A, "Analog Saw", 0.4f).unison (A, 2, 0.1f, 0.7f, 0.7f)
        .wave (B, "Sine Octaves", 0.4f, 0.5f)
        .noise (NoiseType::White, 0.05f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.5f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (8.0f)).mod (M::Lfo1, fine (B), ct (8.0f))
        .lfoHz (1, LfoShape::sine(), 4.0f, LfoMode::Free).lfoRandom (1, false).lfoSmooth (1, 0.5f)
        .amp (0.8f).modBi (M::Lfo2, pid::AmpLevel, 0.2f, M::Macro3)
        .filter (0, FT::LP12, 1800.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .mod (M::Aftertouch, pid::NoiseLevel, 0.1f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .dist (DistType::Tape, 0.45f, 0.8f, 0.5f)
        .env (0, 0.5f, 1.0f, 0.9f, 1.4f)
        .reverb (0.3f, 3.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "HISS").mod (M::Macro2, pid::NoiseLevel, 0.12f)
        .macro (2, "DROPOUTS", 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "warm", "noisy", "vintage", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Rainy Window", "A soft pad of octave sines and a triangle with rain falling behind it, as if heard from inside. The mod wheel brings the rain closer; aftertouch and hard notes open the pad. M1 rain, M2 cutoff, M3 chorus, M4 space.")
        .wave (A, "Sine Octaves", 0.5f).unison (A, 2, 0.08f, 0.7f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, 0, 0, 5.0f)
        .sample (C, "Rain", 0.4f).fixedPitch (C).toFilter2 (C)
        .mod (M::ModWheel, level (C), 0.4f)
        .filter (0, FT::LP12, 1500.0f, 0.1f, 0.0f, 0.3f)
        .filter (1, FT::LP12, 6000.0f, 0.1f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .env (0, 0.7f, 1.0f, 0.9f, 2.0f)
        .chorus (0.3f, 0.4f, 0.4f).reverb (0.3f, 3.5f)
        .macro (0, "RAIN").mod (M::Macro1, level (C), 0.5f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "organic", "soft", "sample", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Crumbling Pad", "A pad that crumbles as you hold it: a sine broken into fewer and fewer steps over three seconds, over a soft triangle. Aftertouch and the mod wheel crumble it further; hard notes start brighter. M1 crumble, M2 crumble time, M3 cutoff, M4 space.")
        .wave (A, "Bit Crush", 0.0f)
        .env (1, 3.0f, 0.0f, 1.0f, 1.5f).mod (M::Env2, pos (A), 0.6f)
        .mod (M::Aftertouch, pos (A), 0.3f)
        .mod (M::ModWheel, pos (A), 0.3f)
        .wave (B, "Triangle", 0.0f, 0.3f)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .env (0, 0.4f, 1.0f, 0.9f, 1.5f)
        .reverb (0.35f, 4.0f)
        .macro (0, "CRUMBLE").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "CRUMBLE TIME").mod (M::Macro2, envP (1, EnvP::Attack), 0.2f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), -oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "glitchy", "evolving", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Wilting Pad", "A pad that wilts: over three seconds of every chord the pitch sinks about a third of a semitone and stays there, like a tape slowing. Aftertouch and the mod wheel open it; hard notes start brighter. M1 wilt, M2 cutoff, M3 detune, M4 space.")
        .wave (A, "Analog Saw", 0.5f).unison (A, 3, 0.12f, 0.7f, 0.8f)
        .wave (B, "Square", 0.0f, 0.3f).tune (B, -1)
        .env (2, 3.0f, 0.0f, 1.0f, 1.0f).envShape (2, 0.3f, 0.0f, 0.0f)
        .modUni (M::Env3, fine (A), -ct (30.0f), M::Macro1).modUni (M::Env3, fine (B), -ct (30.0f), M::Macro1)
        .filter (0, FT::LP24, 1200.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.2f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .dist (DistType::Tape, 0.2f, 0.5f)
        .env (0, 0.4f, 1.0f, 0.9f, 1.4f)
        .reverb (0.35f, 4.0f)
        .macro (0, "WILT", 0.7f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "warm", "evolving", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Voices
    // =========================================================================================
    b.add ("Vocal", "Faded Voices", "The ooh choir, faded: thinned and darkened like an old recording, saturated on tape, drifting a little in pitch. Aftertouch and hard notes bring it forward; the mod wheel thins it. M1 fade, M2 wobble, M3 thin, M4 space.")
        .sample (A, "Choir Ooh", 0.8f)
        .lfoHz (0, LfoShape::sine(), 0.5f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (10.0f), M::Macro2)
        .filter (0, FT::LP12, 1500.0f, 0.1f, 0.0f, 0.3f)
        .filter (1, FT::HP12, 200.0f, 0.1f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::ModWheel, cut (1), oct (1.5f))
        .dist (DistType::Tape, 0.3f, 0.6f)
        .env (0, 0.5f, 1.0f, 0.9f, 1.5f)
        .reverb (0.4f, 4.0f)
        .macro (0, "FADE").mod (M::Macro1, cut (0), -oct (1.5f))
        .macro (1, "WOBBLE", 0.6f)
        .macro (2, "THIN").mod (M::Macro3, cut (1), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "soft", "dreamy", "sample", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Plucks
    // =========================================================================================
    b.add ("Pluck", "Thumb Pluck", "A dark, muted pluck as if played with the thumb: a saw that dulls quickly as it rings, under a low-pass, a little tape. Hard notes are brighter; the mod wheel lets it ring longer. M1 tone, M2 length, M3 drive, M4 room.")
        .wave (A, "Pluck Decay", 0.9f)
        .env (1, 0.0f, 0.3f, 0.0f, 0.2f).modUni (M::Env2, pos (A), -0.5f)
        .filter (0, FT::LP12, 1500.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.4f, 0.0f, 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .dist (DistType::Tape, 0.25f, 0.5f)
        .reverb (0.15f, 1.2f, 0.4f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "lo-fi", "soft", "plucky", "warm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Tape Kalimba", "The kalimba on worn tape: drifting slowly in pitch, saturated, with an echo. Hard notes are brighter; the mod wheel adds a faster flutter. M1 wobble, M2 tone, M3 drive, M4 echo.")
        .sample (A, "Kalimba", 0.8f)
        .lfoHz (0, LfoShape::sine(), 0.5f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (10.0f), M::Macro1)
        .lfoHz (1, LfoShape::sine(), 6.0f, LfoMode::Free).mod (M::Lfo2, fine (A), ct (5.0f), M::ModWheel)
        .filter (0, FT::LP12, 3500.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tape, 0.3f, 0.6f)
        .delay (EighthD, 0.3f, 0.15f).reverb (0.2f, 2.0f)
        .macro (0, "WOBBLE", 0.6f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), -oct (1.5f))
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "lo-fi", "organic", "plucky", "sample", "velocity", "mod-wheel" });

    b.add ("Pluck", "Slowing Pluck", "A pluck that slows to a stop as it dies, like a turntable switched off: the pitch sinks up to an octave over its tail. The mod wheel makes the stop slower; hard notes are brighter. M1 sink, M2 sink time, M3 cutoff, M4 space.")
        .wave (A, "Triangle", 0.0f, 0.7f)
        .wave (B, "Gauss Pulse", 0.4f, 0.4f)
        .env (2, 0.35f, 0.0f, 1.0f, 0.3f).envShape (2, 0.5f, 0.0f, 0.0f)
        .modUni (M::Env3, pitch (A), -st (12.0f), M::Macro1).modUni (M::Env3, pitch (B), -st (12.0f), M::Macro1)
        .mod (M::ModWheel, envP (2, EnvP::Attack), 0.15f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.45f, 0.0f, 0.2f)
        .reverb (0.2f, 2.0f)
        .macro (0, "SINK", 0.7f)
        .macro (1, "SINK TIME").mod (M::Macro2, envP (2, EnvP::Attack), 0.15f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "lo-fi", "experimental", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Warped Pluck", "A pluck from a warped record: the pitch sways a third of a semitone on a slow, steady turn, so every note lands somewhere different. The mod wheel spins it faster; hard notes are brighter. M1 warp, M2 speed, M3 tone, M4 echo.")
        .wave (A, "FM 1-1", 0.3f)
        .env (1, 0.0f, 0.2f, 0.0f, 0.15f).mod (M::Env2, pos (A), 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.6f, LfoMode::Free)
        .mod (M::Lfo1, fine (A), ct (35.0f), M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.5f, 0.0f, 0.3f)
        .dist (DistType::Tape, 0.2f, 0.5f)
        .delay (EighthD, 0.3f, 0.15f)
        .macro (0, "WARP", 0.7f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (1.5f))
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "lo-fi", "hip-hop", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Soft Ping", "A pure sine ping with a tiny buzzing click at the front, a little tape, and an echo: for quiet lo-fi melodies. Hard notes click harder; the mod wheel lets it ring longer. M1 click, M2 length, M3 tape, M4 echo.")
        .wave (A, "Sine", 0.0f, 0.8f)
        .wave (B, "Impulse", 0.8f, 0.0f)
        .env (1, 0.0f, 0.015f, 0.0f, 0.01f).mod (M::Env2, level (B), 0.5f, M::Velocity)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.001f, 0.6f, 0.0f, 0.4f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .dist (DistType::Tape, 0.2f, 0.4f)
        .delay (QuarterD, 0.3f, 0.18f)
        .macro (0, "CLICK").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "TAPE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "lo-fi", "soft", "clean", "plucky", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Keys: only on the piano and music-box samples
    // =========================================================================================
    b.add ("Keys", "Worn Felt Piano", "The felt piano on a worn record: low-passed, saturated, crackling, drifting slowly in pitch. Hard notes are brighter; the mod wheel adds a faster flutter. M1 tone, M2 wobble, M3 crackle, M4 room.")
        .sample (A, "Felt Piano", 0.8f)
        .lfoHz (0, LfoShape::sine(), 0.4f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (7.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 6.0f, LfoMode::Free).mod (M::Lfo2, fine (A), ct (3.0f), M::ModWheel)
        .noise (NoiseType::Crackle, 0.04f)
        .filter (0, FT::LP12, 1800.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.2f))
        .dist (DistType::Tape, 0.3f, 0.6f)
        .env (0, 0.001f, 3.0f, 1.0f, 0.4f)
        .reverb (0.15f, 1.5f, 0.4f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WOBBLE", 0.5f)
        .macro (2, "CRACKLE").mod (M::Macro3, pid::NoiseLevel, 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "lo-fi", "hip-hop", "vintage", "sample", "velocity", "mod-wheel" });

    b.add ("Keys", "Tape Music Box", "The music box on a warbling tape, a little crunched by a low sample rate, in a soft room. Hard notes are brighter; the mod wheel adds a faster flutter. M1 wobble, M2 crunch, M3 tone, M4 space.")
        .sample (A, "Music Box", 0.8f)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (12.0f), M::Macro1)
        .lfoHz (1, LfoShape::sine(), 6.5f, LfoMode::Free).mod (M::Lfo2, fine (A), ct (5.0f), M::ModWheel)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .dist (DistType::Downsample, 0.3f, 0.5f, 0.7f)
        .reverb (0.3f, 3.0f)
        .macro (0, "WOBBLE", 0.6f)
        .macro (1, "CRUNCH").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "dreamy", "sample", "velocity", "mod-wheel" });

    // =========================================================================================
    // Texture
    // =========================================================================================
    b.add ("Texture", "Needle Drop", "A record left spinning: crackle with a tick from the run-out groove once a turn, and the held note humming quietly underneath. The mod wheel brings the hum up; hard notes hum louder. M1 crackle, M2 hum, M3 spin, M4 warmth.")
        .sample (A, "Vinyl", 0.6f).fixedPitch (A)
        .lfoHz (0, LfoShape::pulseDecay(), 0.555f, LfoMode::Free).mod (M::Lfo1, level (A), 0.4f)
        .wave (B, "Sine", 0.0f, 0.35f)
        .mod (M::ModWheel, level (B), 0.3f)
        .mod (M::Velocity, level (B), 0.2f)
        .filter (0, FT::LP12, 3000.0f, 0.1f)
        .dist (DistType::Tape, 0.2f, 0.5f)
        .env (0, 0.2f, 1.0f, 1.0f, 1.5f)
        .reverb (0.15f, 1.5f, 0.4f)
        .macro (0, "CRACKLE").mod (M::Macro1, level (A), 0.4f)
        .macro (1, "HUM").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "SPIN").mod (M::Macro3, lfoRate (0), rateX2)
        .macro (3, "WARMTH").mod (M::Macro4, cut (0), -oct (1.5f))
        .tags ({ "lo-fi", "vintage", "noisy", "sample", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Rooftop Night", "A warm night on a rooftop: insects all around and a soft, detuned chord drifting up from somewhere below. The mod wheel brings the insects closer; hard notes bring the chord forward. M1 insects, M2 distance, M3 detune, M4 space.")
        .sample (A, "Night Insects", 0.35f).fixedPitch (A).toFilter2 (A)
        .wave (B, "Triangle", 0.0f, 0.9f).unison (B, 3, 0.12f, 0.7f, 0.8f)
        .mod (M::ModWheel, level (A), 0.4f)
        .mod (M::Velocity, level (B), 0.2f)
        .filter (0, FT::LP12, 900.0f, 0.1f, 0.0f, 0.3f)
        .filter (1, FT::HP12, 300.0f, 0.1f)
        .env (0, 1.0f, 1.0f, 1.0f, 2.5f)
        .reverb (0.4f, 5.0f)
        .macro (0, "INSECTS").mod (M::Macro1, level (A), 0.4f)
        .macro (1, "DISTANCE").mod (M::Macro2, cut (0), -oct (1.5f))
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (B), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "lo-fi", "ambient", "organic", "sample", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Ghost Tape", "Tape hiss whistling at the held note, as if an older recording were bleeding through: white noise through a narrow band that follows the key and drifts. The mod wheel narrows the band; hard notes add a faint tone. M1 focus, M2 tone, M3 drift, M4 space.")
        .noise (NoiseType::White, 0.6f)
        .wave (A, "Sine", 0.0f, 0.15f)
        .filter (0, FT::BP12, 261.63f, 0.85f, 0.0f, 1.0f)
        .lfoHz (0, LfoShape::sine(), 0.4f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, cut (0), oct (0.1f), M::Macro3)
        .mod (M::ModWheel, reso (0), 0.1f)
        .mod (M::Velocity, level (A), 0.2f)
        .dist (DistType::Tape, 0.3f, 0.6f)
        .env (0, 0.4f, 1.0f, 1.0f, 1.5f)
        .reverb (0.3f, 3.0f)
        .macro (0, "FOCUS").mod (M::Macro1, reso (0), 0.12f)
        .macro (1, "TONE").mod (M::Macro2, level (A), 0.3f)
        .macro (2, "DRIFT", 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "eerie", "noisy", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Murmur Bed", "Whispers taken apart into grains and scattered, low-passed, so they sound like people talking in the next room. The mod wheel fills the room; hard notes are a little closer. M1 crowd, M2 distance, M3 scatter, M4 space.")
        .grain (A, "Whisper", 0.3f, 0.12f, 25.0f, 0.8f).cloud (A, 0.8f, 0.15f, 0.2f, 0.8f, 0.2f).fixedPitch (A)
        .mod (M::ModWheel, oscParam (A, OscP::GrnDensity), 0.3f)
        .mod (M::Velocity, level (A), 0.15f)
        .filter (0, FT::LP12, 1500.0f, 0.1f)
        .filter (1, FT::HP12, 250.0f, 0.1f)
        .env (0, 1.0f, 1.0f, 1.0f, 2.0f)
        .reverb (0.35f, 2.5f)
        .macro (0, "CROWD").mod (M::Macro1, oscParam (A, OscP::GrnDensity), 0.3f)
        .macro (1, "DISTANCE").mod (M::Macro2, cut (0), -oct (1.5f))
        .macro (2, "SCATTER").mod (M::Macro3, oscParam (A, OscP::GrnSpray), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "organic", "granular", "velocity", "mod-wheel" });

    // =========================================================================================
    // Bass
    // =========================================================================================
    b.add ("Bass", "Boom Bap Bass", "A round, short hip-hop bass: a hollow saw over a sine, low-passed with a little knock at the front, saturated on tape. Hard notes knock harder; the mod wheel opens it. M1 tone, M2 knock, M3 drive, M4 length.")
        .wave (A, "Hollow Saw", 0.2f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.5f)
        .filter (0, FT::LP24, 500.0f, 0.2f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.08f, 0.0f, 0.05f).mod (M::Env2, cut (0), oct (1.5f), M::Velocity)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .dist (DistType::Tape, 0.4f, 0.6f)
        .env (0, 0.002f, 0.5f, 0.5f, 0.1f)
        .mono (0.02f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "KNOCK").mod (M::Macro2, envP (1, EnvP::Decay), 0.08f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "LENGTH").mod (M::Macro4, envP (0, EnvP::Sustain), 0.4f)
        .tags ({ "hip-hop", "punchy", "warm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Mellow Low", "A soft, rounded bass with a gentle pluck: a triangle leaning toward a saw, with a faint octave so it reads on small speakers, through a low-pass that closes as the note settles, drifting very slightly in pitch. Hard notes, aftertouch and the mod wheel open it. M1 tone, M2 wobble, M3 drive, M4 shorter.")
        .wave (A, "Tri to Saw", 0.35f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.15f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .lfoHz (0, LfoShape::sine(), 0.5f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (5.0f), M::Macro2)
        .filter (0, FT::LP12, 900.0f, 0.25f, 0.0f, 0.5f)
        .env (1, 0.003f, 0.25f, 0.3f, 0.1f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .dist (DistType::Tape, 0.25f, 0.5f)
        .env (0, 0.004f, 0.6f, 0.45f, 0.12f)
        .mono (0.03f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WOBBLE", 0.5f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "SHORT").mod (M::Macro4, envP (0, EnvP::Sustain), -0.4f)
        .tags ({ "lo-fi", "soft", "warm", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "Hazy Lead", "A soft lead on drifting tape: a triangle leaning toward a saw, a faint sine an octave up, gliding between overlapping notes into a long echo. MPE: pressing adds vibrato and sliding up the key opens it. On an ordinary keyboard aftertouch adds vibrato and the mod wheel brightens it. M1 tone, M2 wobble, M3 echo, M4 drive.")
        .wave (A, "Tri to Saw", 0.05f)
        .wave (B, "Sine", 0.0f, 0.1f).tune (B, 1)
        .set (pid::MpeOn, 1.0f)
        .lfoHz (0, LfoShape::sine(), 0.5f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (8.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (8.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 5.5f, LfoMode::Trigger)
        .mod (M::Lfo2, fine (A), ct (25.0f), M::Aftertouch).mod (M::Lfo2, fine (B), ct (25.0f), M::Aftertouch)
        .mod (M::ModWheel, pos (A), 0.3f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Slide, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .dist (DistType::Tape, 0.3f, 0.6f)
        .env (0, 0.01f, 0.6f, 0.85f, 0.35f)
        .mono (0.08f)
        .delay (QuarterD, 0.4f, 0.25f, DelayMode::Stereo).reverb (0.25f, 3.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WOBBLE", 0.6f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.4f)
        .tags ({ "lo-fi", "soft", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity" });
}

} // namespace cnoidal::bank
