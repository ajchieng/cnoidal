// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Dust": lo-fi and hip-hop chords, warbling pads, plucks, a sampled music box,
// vinyl and tape beds, two round basses and a hazy lead. It is written to
// docs/preset-style-guide.md: every sound answers velocity and the mod wheel, about a third answer
// aftertouch (one is MPE), and the only sound filed as Keys is built on the Music Box sample. Tape here is imitated with slow random pitch drift (wow), a faster flutter, the
// Tape and Downsample stages and noise. It also plays a part of the engine no sound used yet: the
// Impulse table. (Stepped Chords played Sample Hold; it was dropped, so that table is unused again.)
//
// The brief, one line per sound:
//   Chords   Tape Chords (a round pulse and octave sines on drifting tape), Twelve Bit Chords (a
//            crunchy old sampler), Next Door Chords (heard through a wall), Boom Bap Stab (a
//            short, saturated stab with a swung echo), Late Night Chords (soft triangles, a slow
//            tremolo)
//   Pads     Seasick Pad (a deep, slow wow), Cassette Haze (hiss, saturation and dropouts), Rainy
//            Window (a soft pad with rain behind it), Crumbling Pad (a sine crushed into steps as
//            it holds), Wilting Pad (the pitch sinks a little over each chord)
//   Voices   Faded Voices (the ooh choir, faded and wobbling)
//   Plucks   Thumb Pluck (dark and muted), Tape Kalimba (the kalimba on worn tape), Warped Pluck
//            (every note lands somewhere else on a warped record), Soft Ping (a sine with a tiny
//            click)
//   Keys     Tape Music Box (the music box, warbling and crunched)
//   Texture  Needle Drop (even surface crackle over a quiet hum), Rooftop Night (insects
//            and a distant chord), Ghost Tape (hiss whistling at the held note), Murmur Bed
//            (whispers scattered like distant talk)
//   Bass     Boom Bap Bass (round, short, saturated), Mellow Low (a soft triangle)
//
// After the user listened (2026-12-30): dropped Wonky Chords, Stepped Chords, Slowing Pluck and
// Worn Felt Piano; Needle Drop rebuilt on the Crackle noise ("get rid of the random hits": the
// Vinyl sample's loud pops and the once-a-turn tick are gone).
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
    b.add ("Chords", "Tape Chords", "Soft, warm, dusty chords on worn tape: a round pulse and octave sines drifting slowly in pitch, with a little saturation and hiss, for lo-fi hip-hop and R&B. Hard notes open the filter; the mod wheel adds a faster flutter. M1 wobble, M2 hiss, M3 tone, M4 space.")
        .wave (A, "Gauss Pulse", 0.4f)
        .wave (B, "Sine Octaves", 0.3f, 0.5f)
        .filter (0, FT::LP12, 2000.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.003f, 0.6f, 0.3f, 0.4f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .tape (0.2f, 0.05f, 0.4f, 0.18f, 0.3f)                      // the worn tape itself, in place of LFOs, noise and a saturator
        .mod (M::ModWheel, pid::TapeFlutter, 0.5f)
        .env (0, 0.005f, 1.2f, 0.6f, 0.5f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.18f, 2.0f, 0.6f, 0.6f).reverbTone (300.0f, 5500.0f, 25.0f)
        .drift (3)
        .macro (0, "WOBBLE", 0.6f).mod (M::Macro1, pid::TapeWow, 0.8f)
        .macro (1, "HISS").mod (M::Macro2, pid::TapeHiss, 0.45f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "hip-hop", "r&b", "warm", "vintage", "soft", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Twelve Bit Chords", "Gritty, crunchy chords from an old twelve-bit sampler: saws and a triangle, sample-rate reduced so they alias, then filtered, for boom bap and lo-fi hip-hop. Hard notes open them; the mod wheel crunches them further. M1 crunch, M2 cutoff, M3 length, M4 room.")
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
        .tags ({ "hip-hop", "lo-fi", "gritty", "digital", "vintage", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Next Door Chords", "Dark, muffled chords heard through the wall from the flat next door: full saws with almost all their top taken away, for lo-fi hip-hop and moody R&B. Aftertouch and the mod wheel open the door; hard notes leak a little more through. M1 door, M2 room, M3 detune, M4 bass.")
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
        .tags ({ "lo-fi", "dark", "soft", "hip-hop", "r&b", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Boom Bap Stab", "A short, punchy, dusty boom bap chord stab as if lifted from an old record: saws and a square, tape-saturated and low-passed, with a swung echo. Hard notes open it; the mod wheel lets it ring longer. M1 cutoff, M2 drive, M3 length, M4 echo.")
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
        .tags ({ "hip-hop", "punchy", "short", "analog", "lo-fi", "vintage", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Late Night Chords", "Soft, warm late-night chords for lo-fi, R&B and neo-soul: triangles with a faint saw edge, a slow tremolo and a soft room. Aftertouch opens them, the mod wheel speeds the tremolo, hard notes are a little brighter. M1 cutoff, M2 tremolo, M3 length, M4 space.")
        .wave (A, "Triangle", 0.0f, 0.8f)
        .wave (B, "Tri to Saw", 0.25f, 0.4f).tune (B, 0, 0, 4.0f)
        .lfoHz (0, LfoShape::sine(), 3.2f, LfoMode::Free)
        .amp (0.85f).modBi (M::Lfo1, pid::AmpLevel, 0.15f, M::Macro2)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 1.5f)
        .filter (0, FT::LP12, 1600.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.2f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.01f, 1.5f, 0.7f, 0.8f)
        .chorus (0.2f, 0.4f, 0.3f)
        .tape (0.06f, 0.03f, 0.3f, 0.0f, 0.25f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.22f, 2.8f, 0.6f, 0.6f).reverbTone (300.0f, 5500.0f, 25.0f)
        .drift (3)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "TREMOLO", 0.5f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "lo-fi", "downtempo", "soft", "warm", "hip-hop", "r&b", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Pads
    // =========================================================================================
    b.add ("Pad", "Seasick Pad", "A warm, wobbly, detuned lo-fi pad on a tape left in the sun: triangles and a saw slowly swaying a third of a semitone, for hip-hop. The mod wheel speeds the sway; aftertouch and hard notes open it. M1 sway, M2 speed, M3 cutoff, M4 space.")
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
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.28f, 3.2f, 0.6f, 0.6f).reverbTone (300.0f, 5500.0f, 25.0f)
        .drift (3)
        .macro (0, "SWAY", 0.5f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "lo-fi", "dreamy", "detuned", "warm", "hip-hop", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Cassette Haze", "A warm, dusty lo-fi pad from a worn cassette: saws and octave sines saturated on tape under hiss, with odd dropouts and slow pitch drift, for hip-hop beats. The mod wheel opens it, aftertouch brings up the hiss, hard notes start brighter. M1 cutoff, M2 hiss, M3 dropouts, M4 space.")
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
        .tags ({ "lo-fi", "warm", "noisy", "vintage", "hip-hop", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Rainy Window", "A soft, cosy lo-fi pad of octave sines and a triangle with rain falling behind it, as if heard from inside, for chill hip-hop and study beats. The mod wheel brings the rain closer; aftertouch and hard notes open the pad. M1 rain, M2 cutoff, M3 chorus, M4 space.")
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
        .tags ({ "lo-fi", "organic", "soft", "hip-hop", "sample", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Crumbling Pad", "A dark, crunchy lo-fi pad that crumbles as you hold it: a bit-crushed sine breaks into fewer and fewer steps over three seconds, above a soft triangle. Aftertouch and the mod wheel crumble it further; hard notes start brighter. M1 crumble, M2 crumble time, M3 cutoff, M4 space.")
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
        .tags ({ "lo-fi", "glitchy", "evolving", "dark", "digital", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Wilting Pad", "A warm lo-fi pad that wilts: over three seconds of every chord its pitch sinks a third of a semitone and stays, like tape slowing, for hip-hop. Aftertouch and the mod wheel open it; hard notes start brighter. M1 wilt, M2 cutoff, M3 detune, M4 space.")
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
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.25f, 3.0f, 0.6f, 0.6f).reverbTone (300.0f, 5500.0f, 25.0f)
        .drift (3)
        .macro (0, "WILT", 0.7f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "warm", "evolving", "hip-hop", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Voices
    // =========================================================================================
    b.add ("Vocal", "Faded Voices", "A soft, dreamy, faded lo-fi ooh choir, thinned and darkened like an old recording, saturated on tape and drifting a little in pitch, for hip-hop and R&B. Aftertouch and hard notes bring it forward; the mod wheel thins it. M1 fade, M2 wobble, M3 thin, M4 space.")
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
        .tags ({ "lo-fi", "soft", "dreamy", "hip-hop", "r&b", "vintage", "sample", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Plucks
    // =========================================================================================
    b.add ("Pluck", "Thumb Pluck", "A dark, warm, muted pluck as if played with the thumb: a saw that dulls quickly under a low-pass, with a little tape, for lo-fi hip-hop. Hard notes are brighter; the mod wheel lets it ring longer. M1 tone, M2 length, M3 drive, M4 room.")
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
        .tags ({ "lo-fi", "soft", "plucky", "warm", "dark", "short", "hip-hop", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Tape Kalimba", "A warm, mellow kalimba on worn tape, drifting slowly in pitch and saturated, with an echo, for chill lo-fi and hip-hop beats. Hard notes are brighter; the mod wheel adds a faster flutter. M1 wobble, M2 tone, M3 drive, M4 echo.")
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
        .tags ({ "lo-fi", "organic", "plucky", "warm", "hip-hop", "sample", "velocity", "mod-wheel" });

    b.add ("Pluck", "Warped Pluck", "A wobbly lo-fi pluck from a warped vinyl record: the pitch sways a third of a semitone on a slow, steady turn, for chill hip-hop beats. The mod wheel spins it faster; hard notes are brighter. M1 warp, M2 speed, M3 tone, M4 echo.")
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
        .tags ({ "lo-fi", "hip-hop", "plucky", "vintage", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Soft Ping", "A soft, warm, clean sine ping with a tiny buzzing click at the front, a little tape and an echo, for quiet lo-fi hip-hop melodies. Hard notes click harder; the mod wheel lets it ring longer. M1 click, M2 length, M3 tape, M4 echo.")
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
        .tags ({ "lo-fi", "soft", "clean", "plucky", "warm", "hip-hop", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Keys: only on the music-box sample
    // =========================================================================================
    b.add ("Keys", "Tape Music Box", "A dreamy, dusty music box on warbling tape, a little crunched by a low sample rate, in a soft room, for lo-fi hip-hop, R&B intros and nostalgic beats. Hard notes are brighter; the mod wheel adds a faster flutter. M1 wobble, M2 crunch, M3 tone, M4 space.")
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
        .tags ({ "lo-fi", "dreamy", "hip-hop", "r&b", "vintage", "sample", "velocity", "mod-wheel" });

    // =========================================================================================
    // Texture
    // =========================================================================================
    b.add ("Texture", "Needle Drop", "Dusty vinyl crackle from a record left spinning: a soft, even surface noise with the held note humming quietly underneath, for lo-fi hip-hop and boom bap. The mod wheel brings the hum up; hard notes hum louder. M1 crackle, M2 hum, M3 wear, M4 warmth.")
        .noise (NoiseType::Crackle, 0.35f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.35f)
        .mod (M::ModWheel, level (B), 0.3f)
        .mod (M::Velocity, level (B), 0.2f)
        .filter (0, FT::LP12, 3000.0f, 0.1f)
        .dist (DistType::Tape, 0.2f, 0.5f)
        .env (0, 0.2f, 1.0f, 1.0f, 1.5f)
        .reverb (0.15f, 1.5f, 0.4f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.3f)
        .macro (1, "HUM").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "WEAR").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "WARMTH").mod (M::Macro4, cut (0), -oct (1.5f))
        .tags ({ "lo-fi", "vintage", "noisy", "hip-hop", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Rooftop Night", "A warm, organic night texture: insects all around and a soft, detuned chord drifting up from somewhere below, for lo-fi hip-hop and chill R&B intros. The mod wheel brings the insects closer; hard notes bring the chord forward. M1 insects, M2 distance, M3 detune, M4 space.")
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
        .tags ({ "lo-fi", "ambient", "organic", "hip-hop", "r&b", "sample", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Ghost Tape", "An eerie, dusty lo-fi texture of tape hiss whistling at the held note, with a resonance ringing at the newest note and its octave, as if an old recording were bleeding through, for hip-hop intros and interludes. The mod wheel narrows the band; hard notes add a faint tone. M1 focus, M2 tone, M3 drift, M4 space.")
        .noise (NoiseType::White, 0.6f)
        .wave (A, "Sine", 0.0f, 0.15f)
        .filter (0, FT::BP12, 261.63f, 0.85f, 0.0f, 1.0f)
        .lfoHz (0, LfoShape::sine(), 0.4f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, cut (0), oct (0.1f), M::Macro3)
        .mod (M::ModWheel, reso (0), 0.1f)
        .mod (M::Velocity, level (A), 0.2f)
        .dist (DistType::Tape, 0.3f, 0.6f)
        .resonator (ResoChord::Octave, 1.6f, 0.45f, 0.2f)
        .env (0, 0.4f, 1.0f, 1.0f, 1.5f)
        .reverb (0.3f, 3.0f)
        .macro (0, "FOCUS").mod (M::Macro1, reso (0), 0.12f).mod (M::Macro1, pid::ResoMix, 0.3f)
        .macro (1, "TONE").mod (M::Macro2, level (A), 0.3f)
        .macro (2, "DRIFT", 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lo-fi", "eerie", "noisy", "hip-hop", "wavetable", "velocity", "mod-wheel" });

    b.add ("Texture", "Murmur Bed", "A soft, muffled crowd murmur of whispers broken into scattered grains and low-passed, like people talking in the next room, for lo-fi beats and interludes. The mod wheel fills the room; hard notes are a little closer. M1 crowd, M2 distance, M3 scatter, M4 space.")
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
        .tags ({ "lo-fi", "organic", "soft", "granular", "velocity", "mod-wheel" });

    // =========================================================================================
    // Bass
    // =========================================================================================
    b.add ("Bass", "Boom Bap Bass", "A round, short boom bap bass: a hollow saw over a sine, low-passed, with a little knock at the front and tape saturation. Hard notes knock harder; the mod wheel opens it. M1 tone, M2 knock, M3 drive, M4 length.")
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
        .tags ({ "hip-hop", "punchy", "warm", "lo-fi", "short", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Mellow Low", "A soft, mellow, rounded bass with a gentle pluck for lo-fi and R&B: a triangle leaning toward a saw with a faint octave on top, drifting slightly in pitch. Hard notes, aftertouch and the mod wheel open it. M1 tone, M2 wobble, M3 drive, M4 shorter.")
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
        .tags ({ "lo-fi", "soft", "warm", "dry", "hip-hop", "r&b", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "Hazy Lead", "A soft, hazy lo-fi lead on drifting tape: a triangle leaning toward a saw, gliding between overlapping notes into a long echo, for chill hip-hop beats. MPE: pressing adds vibrato and sliding up the key opens it. On an ordinary keyboard aftertouch adds vibrato and the mod wheel brightens it. M1 tone, M2 wobble, M3 echo, M4 drive.")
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
        .tags ({ "lo-fi", "soft", "hip-hop", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity", "glide", "mono" });
}

} // namespace cnoidal::bank
