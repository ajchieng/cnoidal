// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Microsound": pack 11 of docs/presets-500-plan.md. Sounds made of very small
// things (5 to 20 ms grains, clicks, stutters, dropouts, stepped and bitwise waves, data noise),
// for the clicks-and-cuts end of electronic music and for hip-hop and R&B beats that want a
// digital edge. Every sound in it is held to the plan's solid, polished and novelty checks.
//
// The risk in this pack is brittleness: a 5 ms grain or a 3 ms burst is nothing on its own. So
// every click and glitch here sits on something with weight (a low thump, a sine an octave down,
// a warm triangle, tape or a tube), each tonal sound has a full bed under its glitch, and every
// top is cut softly. Nothing is raw digital fizz.
//
// The pack builds two pieces of new material (docs/design-new-material.md): the Periodic Noise
// wavetable (one cycle of seeded noise over a root: Data Burst, Error Bed, Static Hat) and the
// Modem sample (telephone and handshake tones: Corrupt).
//
// The brief, one line per sound (concept, then what is new in it):
//   Texture   Click Field (sparse 5 ms grains of the Glass Hit sample over a low hum), Hush Detail
//             (a quiet, detailed bed of soft clicks and air), Error Bed (digital noise and Bitwise
//             jitter over a Periodic Noise buzz), Dropout Bed (a warm bed with Lo-fi jitter and
//             random gaps)
//   Drums     Thump Click (a short sine thump and a click), Sliced Snare (the Snare sample cut to
//             40 ms and downsampled), Static Hat (a 3 ms burst of digital noise through a
//             high-pass, over a short body), Bit Pop (a pop reduced to steps by Quantize warp),
//             Crumb (a granular burst of the Fire sample over a low thump)
//   Pluck     Grain Pluck (15 ms grains, pitched), Stutter Ping (an FM ping with Stutter
//             repeats; the plan's "Ping Glitch"), Quantized Drop (a water-drop pluck in steps),
//             Bitwise Pluck (an envelope on the Bitwise table's position)
//   Sequence  Odd Meter (a 7-step sequence against a 16-step one: clicks and blips), Random
//             Matrix (every step a random cutoff and octave), Ratchet Roll (ratchets that speed up
//             and stutter; the plan's "Ratchet Glitch"), Data Burst (pitched data noise in 1/32
//             groups)
//   FX        System Crash (Grains freeze, then the bits fall), Corrupt (the Modem sample
//             blurred by Spectral under a rising bitcrush), Pixel Rain (falling stepped blips)
//   Pad       Fine Grain Pad (8 ms grains at a very high density), Jitter Pad (Lo-fi jitter)
//   Lead      Stutter Lead (each note stutters at its start), Fractal Lead (a random position
//             on the Fractal table each note)
//   Bass      Bit Bass (the bits fall as you play harder; the sine under it stays clean)
//
// The plan names two of them with "glitch", a genre word this pack's names keep out of, so they are
// called Stutter Ping and Ratchet Roll. No sequence carries a tune: only roots, octaves and rhythm.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addMicrosound (Bank& b)
{
    b.pack ("Microsound");

    // =========================================================================================
    // Texture: held beds of tiny events, each over a body that holds
    // =========================================================================================
    b.add ("Texture", "Click Field", "A field of tiny clicks over a low, warm hum: five-millisecond grains of a struck glass, scattered and pitched at random, over a soft sine an octave down and a tape-warmed triangle. Hold a chord and the clicks drift across the stereo field while the hum stays put; hard notes click louder. M1 tone, M2 density, M3 echo, M4 space.")
        .grain (A, "Glass Hit", 0.02f, 0.005f, 18.0f, 1.0f).cloud (A, 0.3f, 0.35f, 0.0f, 0.9f, 0.3f, 0.25f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.3f)
        .filter (0, FT::LP24, 3200.0f, 0.1f, 0.15f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.3f, LfoMode::Free).mod (M::Lfo1, oscParam (A, OscP::GrnDensity), 0.15f)
        .env (0, 0.005f, 1.0f, 1.0f, 0.35f)
        .mod (M::Velocity, level (A), 0.2f)
        .tape (0.1f, 0.05f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .delay (Sixteenth, 0.0f, 0.0f).reverb (0.0f, 1.5f).reverbTone (200.0f, 7000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DENSITY").mod (M::Macro2, oscParam (A, OscP::GrnDensity), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f)
        .tags ({ "experimental", "glitchy", "glassy", "granular", "wavetable", "velocity" });

    b.add ("Texture", "Hush Detail", "A very quiet, detailed bed for the space between beats: soft clicks, a breath of air and a faint crackle over a warm, soft triangle that never goes away. Hold a chord under a sparse beat and it fills the room without drawing the ear. M1 tone, M2 detail, M3 echo, M4 space.")
        .grain (A, "Glass Hit", 0.3f, 0.009f, 9.0f, 0.7f).cloud (A, 0.6f, 0.2f, 0.0f, 1.0f, 0.5f, 0.7f)
        .sample (B, "Air", 0.55f)
        .wave (C, "Triangle", 0.0f, 0.4f)
        .noise (NoiseType::Crackle, 0.1f, -0.6f, false, 1.0f)
        .filter (0, FT::LP24, 1800.0f, 0.05f, 0.0f, 0.2f)
        .lfoHz (0, LfoShape::sine(), 0.17f, LfoMode::Free).mod (M::Lfo1, level (B), 0.2f).mod (M::Lfo1, cut (0), oct (0.4f))
        .env (0, 0.01f, 1.0f, 1.0f, 0.4f)
        .tape (0.15f, 0.05f, 0.35f, 0.02f, 0.35f)
        .stereo (1.0f, 200.0f)
        .delay (Eighth, 0.0f, 0.0f).reverb (0.0f, 1.5f).reverbTone (200.0f, 6000.0f, 40.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DETAIL").mod (M::Macro2, oscParam (A, OscP::GrnDensity), 0.3f).mod (M::Macro2, pid::NoiseLevel, 0.1f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f)
        .tags ({ "lo-fi", "experimental", "soft", "airy", "granular", "sample", "wavetable" });

    b.add ("Texture", "Error Bed", "Data errors as a bed: a bitwise wave jumping to a new frame every thirty-second, a Periodic Noise buzz and a little digital noise, all over a warm sine an octave down. Hold a chord for a restless digital floor under a beat; hard notes make the errors louder. M1 tone, M2 errors, M3 echo, M4 space.")
        .wave (A, "Bitwise", 0.3f, 0.45f)
        .wave (B, "Periodic Noise", 0.15f, 0.5f)
        .wave (C, "Sine", 0.0f, 0.55f).tune (C, -1)
        .noise (NoiseType::Digital, 0.06f, -0.4f, false, 1.0f)
        .lfo (0, LfoShape::sawUp(), ThirtySecond, LfoMode::Free).lfoRandom (0, false)
        .mod (M::Lfo1, pos (A), 0.4f).mod (M::Lfo1, pos (B), 0.2f)
        .filter (0, FT::LP24, 2600.0f, 0.15f, 0.2f, 0.3f)
        .env (0, 0.01f, 1.0f, 1.0f, 0.4f)
        .mod (M::Velocity, level (A), 0.25f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.3f)
        .stereo (1.0f, 200.0f)
        .delay (Sixteenth, 0.0f, 0.0f).reverb (0.0f, 1.5f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "ERRORS").mod (M::Macro2, pos (A), 0.3f).mod (M::Macro2, pid::NoiseLevel, 0.08f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f)
        .tags ({ "experimental", "digital", "glitchy", "noisy", "wavetable", "velocity" });

    b.add ("Texture", "Dropout Bed", "A warm, soft bed that keeps dropping out: a detuned wave over a sine an octave down, through a lo-fi stage whose clock wavers, with short gaps of near silence falling at random. Hold a chord for a worn, unreliable backdrop; hard notes open the tone. M1 tone, M2 jitter, M3 echo, M4 space.")
        .wave (A, "Even Bloom", 0.35f, 0.6f).unison (A, 3, 0.1f, 0.7f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1)
        .filter (0, FT::LP24, 1500.0f, 0.15f, 0.1f, 0.3f)
        .seq (0, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -0.8f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -0.75f, 1.0f, 1.0f }, ThirtySecond, SeqMode::Free)
        .seqOrder (0, SeqDir::Random).seqSlidesAll (0, 0.15f)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .lofi (14000.0f, 11.0f, 0.75f, 0.05f, 0.5f, 1.0f)
        .env (0, 0.02f, 1.0f, 1.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .tape (0.15f, 0.05f, 0.3f, 0.0f, 0.3f)
        .stereo (1.0f, 200.0f)
        .delay (Sixteenth, 0.0f, 0.0f).reverb (0.0f, 1.5f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "JITTER").mod (M::Macro2, pid::LofiJitter, 0.25f).mod (M::Macro2, pid::LofiRate, -0.15f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f)
        .tags ({ "lo-fi", "experimental", "warm", "glitchy", "sequencer", "unison", "wavetable", "velocity" });

    // =========================================================================================
    // Drums: every key plays the same hit, each on a low body
    // =========================================================================================
    b.add ("Drums", "Thump Click", "The low hit made from almost nothing: a sine thump that drops two octaves in a few milliseconds, a warm triangle above it and a click on the front, through a tube. Every key plays the same hit; hard hits click harder and drive the tube. M1 tone, M2 click, M3 length, M4 room.")
        .wave (A, "Sine").fixedPitch (A).tune (A, -2, -3).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.45f).fixedPitch (B).tune (B, -1, -3).phase (B, 0.0f, 0.0f)
        .noise (NoiseType::White, 0.0f, 0.2f, false, 0.0f)
        .env (1, 0.0f, 0.018f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (24.0f)).mod (M::Env2, pitch (B), st (24.0f))
        .env (2, 0.0f, 0.003f, 0.0f, 0.003f).modUni (M::Env3, pid::NoiseLevel, 0.6f, M::Velocity)
        .env (0, 0.0005f, 0.2f, 0.0f, 0.08f)
        .dist (DistType::Tube, 0.6f, 0.8f)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .fxFilter (FT::LP12, 9000.0f, 0.05f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .reverb (0.0f, 0.8f).reverbTone (200.0f, 6000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, pid::FxfCutoff, oct (-2.0f))
        .macro (1, "CLICK").mod (M::Macro2, envP (2, EnvP::Decay), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.1f)
        .tags ({ "hip-hop", "experimental", "punchy", "percussive", "dry", "wavetable", "velocity" });

    b.add ("Drums", "Sliced Snare", "A snare cut off after forty milliseconds and downsampled into grit, driven hard, with a short tuned body under it so the slice lands with weight. Every key plays the same hit; hard hits crunch harder. M1 tone, M2 crush, M3 length, M4 room.")
        .sample (A, "Snare", 1.0f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.9f).fixedPitch (B).tune (B, -1, 7).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (B), st (5.0f))
        .filter (0, FT::LP12, 9000.0f, 0.0f, 1.0f).gain (0, 4.0f)
        .env (0, 0.0005f, 0.05f, 0.0f, 0.02f).e (0, EnvP::Hold, 0.04f).envShape (0, 0.0f, 0.3f, -0.45f)
        .dist (DistType::Downsample, 0.6f, 0.75f)
        .transient (-0.5f, 0.6f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .fxFilter (FT::LP12, 7500.0f, 0.05f)
        .tape (0.0f, 0.0f, 0.5f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 0.8f).reverbTone (200.0f, 6000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, pid::FxfCutoff, oct (-2.0f))
        .macro (1, "CRUSH").mod (M::Macro2, pid::DistDrive, 0.2f).mod (M::Macro2, pid::DistLevel, 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Hold), 0.06f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "hip-hop", "gritty", "percussive", "punchy", "sample", "wavetable", "velocity" });

    b.add ("Drums", "Static Hat", "A hat made of static: a three-millisecond burst of digital noise through a high-pass, with a short, buzzing tail of Periodic Noise under it so it ticks with some body. Every key plays the same hit; hard hits are brighter. M1 tone, M2 grit, M3 length, M4 room.")
        .wave (A, "Periodic Noise", 0.6f, 1.0f).fixedPitch (A).tune (A, 0, 7)
        .noise (NoiseType::Digital, 0.6f, 0.0f, false, 0.3f)
        .env (2, 0.0f, 0.003f, 0.0f, 0.003f).modUni (M::Env3, pid::NoiseLevel, 0.4f)
        .filter (0, FT::HP12, 1500.0f, 0.15f, 1.0f)
        .env (0, 0.0f, 0.07f, 0.0f, 0.04f).e (0, EnvP::Hold, 0.012f).envShape (0, 0.0f, 0.3f, -0.45f)
        .dist (DistType::SoftClip, 0.5f, 0.6f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .fxFilter (FT::LP12, 10000.0f, 0.05f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.3f)
        .reverb (0.0f, 0.8f).reverbTone (200.0f, 7000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (-1.5f))
        .macro (1, "GRIT").mod (M::Macro2, pos (A), -0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.06f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "trap", "experimental", "digital", "short", "percussive", "wavetable", "velocity" });

    b.add ("Drums", "Bit Pop", "A single pop in steps: a sine that drops a twelfth as it pops, its wave cut into a few flat steps, over a clean sine an octave down that keeps the pop round. Every key plays the same hit; hard hits are coarser. M1 tone, M2 steps, M3 length, M4 room.")
        .wave (A, "Sine", 0.0f, 0.8f).fixedPitch (A).tune (A, -1).phase (A, 0.0f, 0.0f).warp (A, WarpMode::Quantize, 0.75f)
        .wave (B, "Sine", 0.0f, 0.6f).fixedPitch (B).tune (B, -2).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.03f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (19.0f)).mod (M::Env2, pitch (B), st (19.0f))
        .filter (0, FT::LP12, 9000.0f, 0.0f, 0.6f)
        .env (0, 0.0005f, 0.18f, 0.0f, 0.08f)
        .mod (M::Velocity, warpOf (A), 0.15f)
        .dist (DistType::Tube, 0.5f, 0.7f)
        .fxFilter (FT::LP12, 6000.0f, 0.05f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .reverb (0.0f, 0.8f).reverbTone (200.0f, 6000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, pid::FxfCutoff, oct (-1.5f))
        .macro (1, "STEPS").mod (M::Macro2, warpOf (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "digital", "punchy", "percussive", "warp", "wavetable", "velocity" });

    b.add ("Drums", "Crumb", "A tiny, crumbly hit: a burst of fire crackle chopped into twelve-millisecond grains, over a low sine thump that gives it a floor. Every key plays the same hit; hard hits throw more grains. M1 tone, M2 crumble, M3 length, M4 room.")
        .grain (A, "Fire", 0.3f, 0.012f, 160.0f, 1.0f).cloud (A, 0.6f, 0.3f, 0.0f, 0.7f, 0.0f, 0.4f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.8f).fixedPitch (B).tune (B, -2, 7).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (B), st (12.0f))
        .filter (0, FT::LP24, 5000.0f, 0.1f, 1.0f)
        .env (0, 0.0005f, 0.13f, 0.0f, 0.06f).e (0, EnvP::Hold, 0.02f).envShape (0, 0.0f, 0.3f, -0.45f)
        .mod (M::Velocity, oscParam (A, OscP::GrnDensity), 0.2f)
        .dist (DistType::Tube, 0.45f, 0.7f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 0.8f).reverbTone (200.0f, 6000.0f, 20.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (-1.5f))
        .macro (1, "CRUMBLE").mod (M::Macro2, oscParam (A, OscP::GrnPitchRand), 0.4f).mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.03f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "organic", "percussive", "gritty", "granular", "wavetable", "velocity" });

    // =========================================================================================
    // Pluck
    // =========================================================================================
    b.add ("Pluck", "Grain Pluck", "A pluck made of grains: a warm pad cut into fifteen-millisecond grains and played at the note's pitch, over a triangle an octave down, the filter snapping shut. Play short chords and lines; hard notes are brighter. M1 tone, M2 grain, M3 length, M4 space.")
        .grain (A, "Warm Pad", 0.3f, 0.015f, 120.0f, 0.9f).cloud (A, 0.05f, 0.0f, 0.0f, 0.6f, 0.0f, 0.5f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 1400.0f, 0.15f, 0.1f, 0.4f)
        .env (2, 0.001f, 0.3f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (2.0f))
        .env (0, 0.001f, 0.45f, 0.0f, 0.25f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .tape (0.05f, 0.03f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "GRAIN").mod (M::Macro2, oscParam (A, OscP::GrnDensity), -0.3f).mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f).mod (M::Macro3, envP (2, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "hip-hop", "warm", "plucky", "granular", "wavetable", "velocity" });

    b.add ("Pluck", "Stutter Ping", "An FM pluck that stutters: a sine pinged by a modulator at three times its pitch, over a sine an octave down, with a stutter that now and then catches the front of a note and repeats it. Play sparse notes and chords and let the skips fall where they fall; hard notes ring brighter. M1 tone, M2 stutter, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .wave (C, "Sine", 0.0f, 0.45f).tune (C, -1)
        .env (1, 0.0f, 0.15f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.3f).mod (M::Velocity, xmodOf (A), 0.08f)
        .env (0, 0.0005f, 0.5f, 0.0f, 0.3f)
        .mod (M::Velocity, level (A), 0.1f)
        .stutter (ThirtySecond, 0.0f, 4, 0.3f, 0.0f, 1.0f)
        .dist (DistType::Tube, 0.2f, 0.4f)
        .fxFilter (FT::LP12, 6000.0f, 0.05f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, pid::FxfCutoff, oct (-1.5f)).mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "STUTTER", 0.5f).mod (M::Macro2, pid::StutChance, 0.9f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.07f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "glitchy", "plucky", "fm", "wavetable", "velocity" });

    b.add ("Pluck", "Quantized Drop", "A water drop in steps: a sine that rises into its note the way a drop does, its wave cut into flat steps that smooth out as it rings, over a clean sine an octave down. Play short lines and chords; hard notes are coarser. M1 tone, M2 steps, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.8f).warp (A, WarpMode::Quantize, 0.55f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .env (1, 0.0f, 0.04f, 0.0f, 0.04f).mod (M::Env2, pitch (A), -st (12.0f)).mod (M::Env2, pitch (B), -st (12.0f))
        .env (2, 0.0f, 0.3f, 0.0f, 0.2f).mod (M::Env3, warpOf (A), 0.2f)
        .filter (0, FT::LP24, 3500.0f, 0.1f, 0.1f, 0.3f)
        .env (0, 0.0005f, 0.35f, 0.0f, 0.2f)
        .mod (M::Velocity, warpOf (A), 0.15f)
        .dist (DistType::Tube, 0.2f, 0.4f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "STEPS").mod (M::Macro2, warpOf (A), 0.1f).mod (M::Macro2, level (A), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "digital", "plucky", "warp", "wavetable", "velocity" });

    b.add ("Pluck", "Bitwise Pluck", "A pluck that starts in bit-twiddled grit and settles to a plain tone: an envelope sweeps a bitwise wave down through its frames, over a warm triangle an octave down. Play short lines and chords; hard notes start grittier. M1 tone, M2 grit, M3 length, M4 space.")
        .wave (A, "Bitwise", 0.0f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1)
        .env (1, 0.0f, 0.25f, 0.0f, 0.2f).mod (M::Env2, pos (A), 0.25f).mod (M::Velocity, pos (A), 0.1f)
        .filter (0, FT::LP24, 900.0f, 0.15f, 0.15f, 0.4f)
        .env (2, 0.001f, 0.25f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (1.2f))
        .env (0, 0.0005f, 0.4f, 0.0f, 0.22f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .dist (DistType::Tube, 0.2f, 0.4f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "GRIT").mod (M::Macro2, pos (A), 0.15f).mod (M::Macro2, level (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "digital", "gritty", "plucky", "wavetable", "velocity" });

    // =========================================================================================
    // Sequence: hold a chord; rhythm, roots and octaves only
    // =========================================================================================
    b.add ("Sequence", "Odd Meter", "Clicks and pitched blips in two meters at once: a seven-step pattern sets the clicks and lifts blips an octave, against a sixteen-step pattern of blip hits, over a soft triangle pulse an octave down. Hold a chord and the two lines drift against each other and meet again every seven bars; hard notes are brighter. M1 tone, M2 grit, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.0f).tune (A, 1)
        .wave (B, "FM 2-1", 0.2f, 0.0f)
        .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1)
        .noise (NoiseType::Digital, 0.0f, 0.0f, false, 0.4f)
        .seq (0, { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f }, Sixteenth, SeqMode::Trigger)
        .seq (1, { 1.0f, 0.0f, 0.6f, 0.0f, 0.0f, 1.0f, 0.0f, 0.6f, 1.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.6f, 1.0f, 0.0f }, Sixteenth, SeqMode::Trigger)
        .lfo (1, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger)
        .modBi (M::Seq1, pitch (A), st (12.0f)).modBi (M::Seq1, pitch (B), st (12.0f))
        .modBi (M::Seq2, level (A), 0.9f, M::Lfo2).modBi (M::Seq2, level (B), 0.5f, M::Lfo2)
        .modBi (M::Seq1, pid::NoiseLevel, 0.3f, M::Lfo2)
        .modBi (M::Seq2, level (C), 0.3f)
        .filter (0, FT::LP24, 3000.0f, 0.15f, 0.1f, 0.3f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.25f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tube, 0.2f, 0.4f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .delay (EighthD, 0.0f, 0.0f).reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "GRIT").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pid::NoiseColor, 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "rhythmic", "digital", "sequencer", "wavetable", "velocity" });

    b.add ("Sequence", "Random Matrix", "A chord that rolls the dice on every sixteenth: each step picks its own cutoff, resonance and octave at random, over a sine an octave down that holds the root. Hold a chord and no two bars come out the same, though the root never moves; hard notes open it further. M1 tone, M2 chaos, M3 echo, M4 space.")
        .wave (A, "Harmonic Comb", 0.4f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .seq (0, { 0.0f, 1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f }, Sixteenth, SeqMode::Trigger).seqOrder (0, SeqDir::Random)
        .modBi (M::Seq1, pitch (A), st (12.0f))
        .lfo (0, LfoShape::sawUp(), Sixteenth, LfoMode::Trigger).lfoRandom (0, false)
        .lfo (1, LfoShape::sawUp(), Sixteenth, LfoMode::Trigger).lfoRandom (1, false)
        .filter (0, FT::LP24, 1200.0f, 0.3f, 0.15f, 0.3f)
        .mod (M::Lfo1, cut (0), oct (1.6f)).mod (M::Lfo2, reso (0), 0.2f)
        .modBi (M::Random, pos (A), 0.2f)
        .lfo (2, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger)
        .amp (0.3f).modUni (M::Lfo3, pid::AmpLevel, 0.7f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.25f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tube, 0.2f, 0.4f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .delay (EighthD, 0.0f, 0.0f).reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "CHAOS").mod (M::Macro2, reso (0), 0.25f).mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "rhythmic", "digital", "sequencer", "wavetable", "velocity" });

    b.add ("Sequence", "Ratchet Roll", "Ratchets that speed up and stutter: hits that start a beat apart and crowd closer and closer into a roll by the end of every bar, now and then caught and repeated a little lower, on a square over a sine an octave down. Hold a chord and let it roll into the next bar; hard notes are brighter. M1 tone, M2 stutter, M3 echo, M4 space.")
        .wave (A, "Analog Square", 0.25f, 0.55f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1)
        .noise (NoiseType::White, 0.0f, 0.3f, false, 0.3f)
        .seq (0, { 1, -1, -1, -1, -1, -1, -1, -1,   1, -1, -1, -1, -1, -1, 1, -1,
                   -1, -1, 1, -1, -1, 1, -1, 1,   -1, 1, 1, 1, 1, 1, 1, 1 }, ThirtySecond, SeqMode::Trigger)
        .lfo (0, LfoShape::pulseDecay(), ThirtySecond, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f, M::Lfo1)
        .modUni (M::Seq1, pid::NoiseLevel, 0.12f, M::Lfo1)
        .filter (0, FT::LP24, 2400.0f, 0.5f, 0.15f, 0.3f)
        .stutter (ThirtySecond, 0.35f, 4, 0.2f, 0.3f, 1.0f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.25f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tube, 0.25f, 0.45f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .delay (EighthD, 0.0f, 0.0f).reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "STUTTER").mod (M::Macro2, pid::StutChance, 0.3f).mod (M::Macro2, pid::StutPitch, 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "rhythmic", "glitchy", "sequencer", "wavetable", "velocity" });

    b.add ("Sequence", "Data Burst", "Bursts of pitched data noise in groups of thirty-seconds: a Periodic Noise wave jumping to a new frame on every step and now and then an octave up, gated into short clusters, over a sine an octave down that pulses with it. Hold a chord for machine chatter locked to the beat; hard notes are brighter. M1 tone, M2 noise, M3 echo, M4 space.")
        .wave (A, "Periodic Noise", 0.55f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .lfo (0, LfoShape::sawUp(), ThirtySecond, LfoMode::Trigger).lfoRandom (0, false).mod (M::Lfo1, pos (A), 0.3f)
        .seq (0, { 1, 1, 1, -1,   1, 1, -1, -1,   1, -1, 1, 1,   1, 1, 1, 1,
                   -1, -1, 1, 1,   1, -1, 1, -1,   1, 1, 1, -1,   -1, 1, 1, -1 }, ThirtySecond, SeqMode::Trigger)
        .seqSlidesAll (0, 0.08f)
        .seq (1, { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }, Sixteenth, SeqMode::Trigger)
        .modBi (M::Seq2, pitch (A), st (12.0f))
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .filter (0, FT::LP24, 3000.0f, 0.15f, 0.15f, 0.3f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.25f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .delay (EighthD, 0.0f, 0.0f).reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "NOISE").mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "digital", "rhythmic", "noisy", "sequencer", "wavetable", "velocity" });

    // =========================================================================================
    // FX: one long note each
    // =========================================================================================
    b.add ("FX", "System Crash", "Everything freezes, then crumbles: a restless digital tone is caught by the grains a quarter of a second in and held there, chattering on the same instant, while its bits fall away over a few seconds into a coarse, low crackle. Hold one note for the whole crash and let go to end it. M1 tone, M2 crumble, M3 length, M4 space.")
        .wave (A, "Digital Chaos", 0.3f, 0.6f).unison (A, 3, 0.15f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1)
        .wave (C, "Bitwise", 0.5f, 0.3f)
        .lfo (0, LfoShape::sawUp(), ThirtySecond, LfoMode::Free).lfoRandom (0, false)
        .mod (M::Lfo1, pos (A), 0.3f).mod (M::Lfo1, pos (C), 0.3f)
        .filter (0, FT::LP24, 3000.0f, 0.15f, 0.2f, 0.3f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.4f)
        .grains (250.0f, 60.0f, 40.0f, 0.0f, 0.15f, 0.2f, 0.0f).set (pid::GrainFreeze, 1.0f)
        .env (3, 0.03f, 0.1f, 1.0f, 0.3f).e (3, EnvP::Delay, 0.3f).modUni (M::Env4, pid::GrainMix, 1.0f)
        .lofi (48000.0f, 16.0f, 0.2f, 0.0f, 0.8f, 1.0f)
        .env (2, 3.0f, 0.1f, 1.0f, 0.5f).modUni (M::Env3, pid::LofiBits, -0.85f).modUni (M::Env3, pid::LofiRate, -0.55f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 1.6f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "CRUMBLE").mod (M::Macro2, envP (2, EnvP::Attack), -0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "glitchy", "digital", "evolving", "unison", "wavetable" });

    b.add ("FX", "Corrupt", "A file corrupting as it plays: a modem's handshake and data hiss, blurred more and more into a smear while a bitcrush rises over it, over a low sine and buzz that hold the note. Hold one note for the whole gesture; the key sets the pitch of the sine and the buzz, and the line plays at its own speed. M1 tone, M2 corruption, M3 length, M4 space.")
        .sample (A, "Modem", 0.9f, 0.38f).fixedPitch (A).loop (A, LoopMode::Forward, 0.74f, 0.97f, 0.1f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Periodic Noise", 0.1f, 0.45f).tune (C, -1)
        .spectral (0.2f, 0.6f)
        .dist (DistType::Bitcrush, 0.05f, 0.9f)
        .env (2, 2.5f, 0.1f, 1.0f, 0.5f).modUni (M::Env3, pid::SpecBlur, 0.75f).modUni (M::Env3, pid::DistDrive, 0.6f)
        .filter (0, FT::LP24, 5000.0f, 0.1f, 0.1f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.4f)
        .tape (0.05f, 0.03f, 0.35f, 0.0f, 0.3f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 1.6f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "CORRUPT").mod (M::Macro2, pid::SpecBlur, 0.2f).mod (M::Macro2, pid::DistDrive, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "glitchy", "digital", "noisy", "evolving", "sample", "wavetable" });

    b.add ("FX", "Pixel Rain", "Stepped blips falling like rain: on every sixteenth a blip drops an octave as it sounds, its wave cut into flat steps, landing on the root or an octave or two above at random, over a low sine that holds the note. Hold one note for a shower of falling pixels. M1 tone, M2 steps, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.0f).tune (A, 1).warp (A, WarpMode::Quantize, 0.65f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.4f)
        .lfo (0, LfoShape::sawDown(), Sixteenth, LfoMode::Trigger).modUni (M::Lfo1, pitch (A), st (12.0f))
        .seq (0, { 0.0f, 1.0f, 0.5f, 0.0f, 0.5f, 1.0f, 0.0f, 0.5f }, Sixteenth, SeqMode::Trigger).seqOrder (0, SeqDir::Random)
        .modBi (M::Seq1, pitch (A), st (24.0f))
        .lfo (1, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger).modUni (M::Lfo2, level (A), 0.8f)
        .filter (0, FT::LP24, 4000.0f, 0.1f, 0.1f, 0.2f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.4f)
        .dist (DistType::Tube, 0.2f, 0.4f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .delay (EighthD, 0.0f, 0.0f).reverb (0.0f, 1.6f).reverbTone (200.0f, 6000.0f, 30.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "STEPS").mod (M::Macro2, warpOf (A), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "digital", "glitchy", "warp", "sequencer", "wavetable" });

    // =========================================================================================
    // Pad
    // =========================================================================================
    b.add ("Pad", "Fine Grain Pad", "A pad made of very fine grains: a warm pad sample cut into eight-millisecond grains, nearly two hundred a second, so it reads as one smooth tone with a living, rustling surface, over a sine an octave down and a soft triangle. Hold chords; hard notes open it, and the mod wheel scatters the grains wider. M1 tone, M2 grain, M3 release, M4 space.")
        .grain (A, "Warm Pad", 0.4f, 0.008f, 180.0f, 0.85f).cloud (A, 0.15f, 0.02f, 0.05f, 0.9f, 0.0f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.25f)
        .filter (0, FT::LP24, 2200.0f, 0.15f, 0.1f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.2f, LfoMode::Trigger).lfoPhase (0, 0.25f).mod (M::Lfo1, cut (0), oct (0.4f))
        .lfoHz (1, LfoShape::sine(), 0.13f, LfoMode::Free).mod (M::Lfo2, pos (A), 0.08f)
        .env (0, 0.03f, 1.0f, 1.0f, 0.45f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, oscParam (A, OscP::GrnSpray), 0.4f)
        .tape (0.1f, 0.05f, 0.3f, 0.0f, 0.3f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 1.6f).reverbTone (200.0f, 6000.0f, 40.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "GRAIN").mod (M::Macro2, oscParam (A, OscP::GrnDensity), -0.35f).mod (M::Macro2, oscParam (A, OscP::GrnSize), 0.1f)
        .macro (2, "RELEASE").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "r&b", "ambient", "smooth", "warm", "granular", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Jitter Pad", "A soft pad that shimmers because its clock will not keep still: a detuned saw over a sine an octave down and a triangle an octave up, through a lo-fi stage whose sample clock wavers and scatters a fine shimmer over the warm tone. Hold chords; hard notes open it, the mod wheel makes the clock more unsteady, and on an MPE controller sliding up a key opens that note while pressing lifts its upper octave. M1 tone, M2 jitter, M3 release, M4 space.")
        .wave (A, "Analog Saw", 0.0f, 0.55f).unison (A, 4, 0.12f, 0.7f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.3f).tune (C, 1)
        .filter (0, FT::LP24, 1600.0f, 0.15f, 0.1f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.18f, LfoMode::Trigger).lfoPhase (0, 0.25f).mod (M::Lfo1, cut (0), oct (0.5f))
        .lofi (16000.0f, 12.0f, 0.8f, 0.0f, 0.5f, 1.0f)
        .env (0, 0.04f, 1.0f, 1.0f, 0.45f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, pid::LofiJitter, 0.2f)
        .set (pid::MpeOn, 1.0f)
        .mod (M::Slide, cut (0), oct (1.0f))
        .mod (M::Aftertouch, level (C), 0.3f)
        .tape (0.1f, 0.05f, 0.3f, 0.0f, 0.3f)
        .stereo (1.0f, 200.0f)
        .reverb (0.0f, 1.6f).reverbTone (200.0f, 6000.0f, 40.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "JITTER").mod (M::Macro2, pid::LofiJitter, 0.2f).mod (M::Macro2, pid::LofiRate, -0.15f)
        .macro (2, "RELEASE").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "lo-fi", "r&b", "warm", "lush", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch", "mpe" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "Stutter Lead", "A lead whose notes stutter as they start: the front of each new note is caught and repeated in sixty-fourths before it settles into a warm, driven saw over a sine an octave down. Play lines with a little space between the notes so each one stutters in; hard notes are brighter, and the mod wheel adds vibrato. M1 tone, M2 stutter, M3 echo, M4 space.")
        .wave (A, "Analog Saw", 0.0f, 0.7f).unison (A, 3, 0.08f)
        .wave (B, "Analog Square", 0.0f, 0.35f).tune (B, -1)
        .wave (C, "Sine", 0.0f, 0.45f).tune (C, -1)
        .filter (0, FT::LP24, 2400.0f, 0.2f, 0.2f, 0.4f)
        .env (2, 0.001f, 0.4f, 0.3f, 0.2f).mod (M::Env3, cut (0), oct (1.5f))
        .env (0, 0.002f, 0.5f, 0.8f, 0.25f)
        .stutter (SixtyFourth, 1.0f, 4, 0.15f, 0.0f, 0.0f)
        .env (3, 0.0f, 0.15f, 0.0f, 0.05f).e (3, EnvP::Delay, 0.03f).modUni (M::Env4, pid::StutMix, 0.85f)
        .mono (0.0f, false)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tube, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .delay (Eighth, 0.0f, 0.0f).reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .wheelVibrato (20.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "STUTTER").mod (M::Macro2, envP (3, EnvP::Decay), 0.15f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "trap", "experimental", "gritty", "glitchy", "mono", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Fractal Lead", "A lead that is never quite the same twice: each note lands on a random place in a fractal wave, from soft to bright and buzzing, over a sine an octave down and a tube. Play lines and let every note pick its own colour; hard notes and pressure are brighter, the mod wheel adds vibrato, and on an MPE controller sliding up the key moves a note's colour. M1 tone, M2 colour, M3 echo, M4 space.")
        .wave (A, "Fractal", 0.45f, 0.7f)
        .modBi (M::Random, pos (A), 0.3f)
        .set (pid::MpeOn, 1.0f)
        .mod (M::Slide, pos (A), 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.25f)
        .filter (0, FT::LP24, 1600.0f, 0.15f, 0.15f, 0.4f)
        .env (2, 0.001f, 0.5f, 0.25f, 0.2f).mod (M::Env3, cut (0), oct (2.0f)).mod (M::Env3, pos (A), 0.2f)
        .env (0, 0.002f, 0.6f, 0.8f, 0.25f)
        .mono (0.05f, true, true)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::Tube, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .delay (Eighth, 0.0f, 0.0f).reverb (0.0f, 1.4f).reverbTone (200.0f, 6000.0f, 30.0f)
        .wheelVibrato (20.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "COLOUR").mod (M::Macro2, pos (A), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f).mod (M::Macro4, pid::ReverbDecay, 0.05f)
        .tags ({ "experimental", "digital", "bright", "mono", "wavetable", "velocity", "mod-wheel", "aftertouch", "mpe" });

    // =========================================================================================
    // Bass
    // =========================================================================================
    b.add ("Bass", "Bit Bass", "A bass that loses bits as you dig in: a clean sine on the note and a sub an octave below carry it while a tube-warm layer above them is cut into coarser and coarser steps the harder you play, and a lo-fi stage drops bits with it. Play soft for a round bass and hard for a crunchy one; the mod wheel opens the top. M1 tone, M2 bits, M3 length, M4 sub.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f).direct (A)
        .wave (B, "Tube Bass", 0.45f, 0.55f).phase (B, 0.0f, 0.0f).warp (B, WarpMode::Quantize, 0.45f)
        .sub (SubShape::Sine, -1, 0.5f, true)
        .mod (M::Velocity, warpOf (B), 0.3f)
        .filter (0, FT::LP24, 900.0f, 0.15f, 0.1f, 0.5f)
        .env (2, 0.001f, 0.25f, 0.2f, 0.15f).mod (M::Env3, cut (0), oct (1.5f))
        .env (0, 0.001f, 0.8f, 0.7f, 0.15f)
        .mono (0.0f, false)
        .lofi (48000.0f, 16.0f, 0.0f, 0.0f, 1.0f, 0.6f)
        .mod (M::Velocity, pid::LofiBits, -0.55f)
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .stereo (1.0f, 150.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BITS").mod (M::Macro2, warpOf (B), 0.15f).mod (M::Macro2, level (B), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.3f)
        .tags ({ "trap", "hip-hop", "gritty", "sub", "digital", "mono", "warp", "wavetable", "velocity", "mod-wheel" });
}

} // namespace cnoidal::bank
