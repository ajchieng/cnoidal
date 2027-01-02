// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Low End": subs, long booming basses, analog mono basses and FM basses, plus a
// bass line held by the step sequencer. It is written to docs/preset-style-guide.md: every bass
// stays mono at the bottom, answers velocity and the mod wheel, and promises no real instrument.
// It also plays parts of the engine no sound used yet: the Clipped Sine, Cnoidal Fold, Resonant
// Square, Band Sweep, Sync Square, Tri to Saw, Saw Build, Square Build, Power Stack, Rectifier,
// Triangle Sync, FM 3-2, FM 7-1, FM Feedback, FM Octave, FM Cascade, Phase Distortion,
// Wavefolder, Triangle Fold, Saw Fold, Odd Even, Reso Window and Chirp tables, the Sub Boom and
// Kick Punch samples, and the tags clean, smooth, long, thin, gritty, hip-hop, lo-fi and downtempo.
//
// The brief, one line per sound:
//   Subs       Clean Floor (a pure sine and a click), Clipped Sub (a sine clipped flatter),
//              Folding Cnoidal (a sub that folds into cnoidal crests), Swelling Sub (a slow swell
//              for breakdowns), Breathing Sub (octaves that breathe over a still floor), Rumble
//              Floor (low noise moving with the note), Sliding Sub (a legato slide), Pocket Sub
//              (short and punchy, out of the kick's way)
//   Booms      Long Boom (seconds of tail, slides legato), Slide Boom (glides on every note,
//              tube-driven), Hard Boom (hard clipped, a rectifier's octave), Rolling Boom (the
//              sampled sub boom played as a bass), Soft Boom (no knock, a closing low-pass),
//              Knock Boom (a sampled kick's knock over a tuned boom), Crushed Boom (bits and
//              crackle), Sagging Boom (the pitch sinks over the note), Square Boom (a square under
//              a closing filter), Cnoidal Boom (a crest that grows when played hard)
//   Analog     Square Squelch (a resonant square table swept), Nasal Band (a band of harmonics
//              rising), Wide Pulse Mono (drifting pulse, a wide octave above), Octave Push (two
//              saws into a ladder), Square Snap (a synced square that snaps back), Opening
//              Triangle (a triangle opening into a saw), Driven Ladder (drive inside the filter),
//              Thin Line (a narrow pulse to layer over a sub), Building Saw (harmonics added one
//              by one), Hollow Build (odd harmonics, a few at a time), Gliding Mono (portamento on
//              every note), Twin Square (two squares beating), Power Bass (fifth and octave in the
//              wave), Octave Rectifier (the octave folded in), Sync Triangle (a soft synced line)
//   Digital    Ratio Bass (FM 3:2), Clang Bass (FM 7:1, a clang that falls away), Feedback Bass
//              (a sine tearing toward a saw), Round FM (the octave table, woody), Cascade Bass
//              (three operators, a growl), Phase Bend Bass (a peak swept with no filter), Two Op
//              Punch (live FM, the modulator at 3:1), Folded Sine (the wavefolder), Soft
//              Fold (a folded triangle), Folded Pluck (a folded saw that snaps), Odd and Even
//              (hollow to nasal), Moving Peak (a resonant window that talks), Zap Bass (a chirp)
//   Sequence   Gallop Bass (an eighth and two sixteenths)
//
// Dropped after the user listened (2026-12-30): Soft Triangle Sub ("sounds like soft boom"), Sub
// and Fifth and Rolling Sixteenths.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addLowEnd (Bank& b)
{
    b.pack ("Low End");

    // =========================================================================================
    // Subs
    // =========================================================================================
    b.add ("Bass", "Clean Floor", "A pure sine sub with no drive and no filter, only a quick blip of pitch at the front so it lands on time. Play hard for more blip; the mod wheel adds a quiet sine an octave up so it reads on small speakers. M1 click, M2 octave, M3 shorter.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .mod (M::ModWheel, level (B), 0.35f)
        .mod (M::Velocity, level (B), 0.1f)
        .env (1, 0.0005f, 0.008f, 0.0f, 0.01f).mod (M::Env2, pitch (A), st (12.0f), M::Velocity)
        .env (0, 0.001f, 0.8f, 0.85f, 0.12f)
        .mono (0.02f)
        .macro (0, "CLICK").mod (M::Macro1, envP (1, EnvP::Decay), 0.08f)
        .macro (1, "OCTAVE").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "sub", "clean", "deep", "hip-hop", "trap", "r&b", "smooth", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Clipped Sub", "A sub whose sine is clipped flatter by harder notes, so it grows a buzz on top while the floor stays round. The mod wheel clips it further. M1 clip, M2 darker, M3 shorter.")
        .wave (A, "Clipped Sine", 0.35f).phase (A, 0.0f, 0.0f)
        .mod (M::Velocity, pos (A), 0.4f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP24, 2000.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.003f, 0.6f, 0.9f, 0.12f)
        .mono (0.04f)
        .macro (0, "CLIP").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "DARK").mod (M::Macro2, cut (0), -oct (2.0f))
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "sub", "warm", "hip-hop", "gritty", "deep", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Folding Cnoidal", "A bass on a folding cnoidal wave, round at rest, that folds into a buzzing train of crests as the mod wheel or aftertouch rises. Hard notes start folded and relax back. M1 fold, M2 relax time, M3 drive.")
        .wave (A, "Cnoidal Fold", 0.05f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.25f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.4f, M::Velocity)
        .mod (M::Velocity, pos (A), 0.1f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .mod (M::Aftertouch, pos (A), 0.3f)
        .filter (0, FT::LP24, 2500.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.003f, 0.6f, 0.9f, 0.12f)
        .mono (0.03f)
        .dist (DistType::Tube, 0.1f, 0.5f)
        .macro (0, "FOLD").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "RELAX").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "sub", "deep", "evolving", "dry", "cnoidal", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Swelling Sub", "A sub that swells in over about a third of a second and hangs on after release, for breakdowns and long notes under a pad. Soft notes swell slower; the mod wheel adds a slow tremolo. M1 swell time, M2 warmth, M3 tail.")
        .wave (A, "Sine Octaves", 0.0f).phase (A, 0.0f, 0.0f)
        .env (0, 0.35f, 1.0f, 1.0f, 1.5f)
        .mod (M::Velocity, envP (0, EnvP::Attack), -0.15f)
        .lfoHz (0, LfoShape::sine(), 3.0f, LfoMode::Free).modBi (M::Lfo1, pid::AmpLevel, 0.3f, M::ModWheel)
        .filter (0, FT::LP12, 600.0f, 0.05f, 0.0f, 0.5f)
        .mono (0.08f)
        .dist (DistType::Tube, 0.1f, 0.5f)
        .macro (0, "SWELL").mod (M::Macro1, envP (0, EnvP::Attack), 0.3f)
        .macro (1, "WARMTH").mod (M::Macro2, pos (A), 0.3f).mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "TAIL").mod (M::Macro3, envP (0, EnvP::Release), 0.25f)
        .tags ({ "sub", "soft", "long", "downtempo", "deep", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Breathing Sub", "A sine sub whose upper octaves breathe in and out about once every four seconds, moving over a floor that stays still. Hard notes start with more octaves; the mod wheel speeds the breath. M1 octaves, M2 breath speed, M3 drive.")
        .wave (A, "Sine Octaves", 0.1f).phase (A, 0.0f, 0.0f)
        .lfoHz (0, LfoShape::sine(), 0.25f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.2f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .env (0, 0.005f, 0.6f, 0.9f, 0.15f)
        .mono (0.04f)
        .dist (DistType::Tube, 0.1f, 0.5f)
        .macro (0, "OCTAVES").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "sub", "evolving", "deep", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Rumble Floor", "A dark sine sub carrying a band of brown noise, a rumble that follows the note through a filter the sine skips. Hard notes rumble more; the mod wheel opens the rumble into a growl. M1 rumble, M2 cutoff, M3 shorter.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f).direct (A)
        .noise (NoiseType::Brown, 0.14f, -0.5f, false, 0.0f)
        .filter (0, FT::LP24, 400.0f, 0.35f, 0.2f, 0.5f)
        .mod (M::Velocity, pid::NoiseLevel, 0.15f)
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .env (0, 0.003f, 0.6f, 0.9f, 0.15f)
        .mono (0.03f)
        .macro (0, "RUMBLE").mod (M::Macro1, pid::NoiseLevel, 0.3f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "sub", "dark", "noisy", "deep", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Sliding Sub", "A smooth sine-and-triangle sub that slides between legato notes slowly enough to hear the bend. Hard notes have more triangle; the mod wheel adds a slow vibrato. M1 brightness, M2 vibrato speed, M3 shorter.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.3f).phase (B, 0.0f, 0.0f)
        .mod (M::Velocity, level (B), 0.25f)
        .wheelVibrato (15.0f, 4.5f)
        .env (0, 0.004f, 0.6f, 0.9f, 0.15f)
        .mono (0.18f)
        .macro (0, "BRIGHT").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "VIBRATO").mod (M::Macro2, lfoRate (3), rateX2)
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "sub", "smooth", "hip-hop", "drill", "r&b", "deep", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Pocket Sub", "A short, punchy house sub: a sine that dips in pitch as it hits and decays in under half a second. Hard notes punch longer; the mod wheel lengthens the note. M1 punch, M2 decay, M3 grit.")
        .wave (A, "Sine", 0.0f, 1.0f).phase (A, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.03f, 0.0f, 0.03f).mod (M::Env2, pitch (A), st (7.0f))
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.05f)
        .env (0, 0.001f, 0.38f, 0.0f, 0.08f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.3f, 0.6f)
        .macro (0, "PUNCH").mod (M::Macro1, envP (1, EnvP::Decay), 0.1f)
        .macro (1, "DECAY").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "GRIT").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "sub", "punchy", "short", "house", "deep", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Booms: long, pitched sub basses for trap and hip-hop
    // =========================================================================================
    b.add ("Bass", "Long Boom", "A long sub boom: a sine that falls in pitch as it lands, with tube saturation and a decay that rings on for about three seconds. Notes played legato slide. Hard notes knock longer; the mod wheel adds drive. M1 tail, M2 knock, M3 drive.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (12.0f))
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.05f)
        .env (0, 0.001f, 3.0f, 0.0f, 0.4f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.06f)
        .dist (DistType::Tube, 0.25f, 0.8f)
        .mod (M::ModWheel, pid::DistDrive, 0.4f)
        .macro (0, "TAIL").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "KNOCK").mod (M::Macro2, envP (1, EnvP::Decay), 0.1f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .tags ({ "long", "deep", "hip-hop", "trap", "sub", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Slide Boom", "A buzzing, tube-driven sine boom that glides from note to note over about a tenth of a second, even when notes do not overlap. Hard notes are dirtier; the mod wheel opens the low-pass. M1 drive, M2 tone, M3 tail.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.04f, 0.0f, 0.04f).mod (M::Env2, pitch (A), st (7.0f))
        .filter (0, FT::LP24, 900.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.001f, 2.2f, 0.0f, 0.3f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.12f, true, false)
        .dist (DistType::Tube, 0.55f, 1.0f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .mod (M::ModWheel, cut (0), oct (2.5f))
        .macro (0, "DRIVE").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "TAIL").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .tags ({ "hip-hop", "trap", "gritty", "long", "sub", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Hard Boom", "A sine boom pushed into hard clipping, nearly square at first and softening toward a sine as it rings out. Hard notes clip harder; the mod wheel and aftertouch bring in a rectified layer that rings an octave up. M1 clip, M2 octave grit, M3 tail.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Rectifier", 0.3f, 0.0f).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.06f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (10.0f))
        .env (0, 0.001f, 1.8f, 0.0f, 0.25f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.05f)
        .dist (DistType::HardClip, 0.5f, 1.0f)
        .mod (M::ModWheel, level (B), 0.4f)
        .mod (M::Aftertouch, level (B), 0.3f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .macro (0, "CLIP").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "OCTAVE").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "TAIL").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .tags ({ "dirty", "aggressive", "hip-hop", "trap", "gritty", "sub", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Rolling Boom", "The sampled sub boom, pitched to each note as a bass, folded by a sine shaper until it buzzes, plus a quiet octave-up sine. Hard notes boom louder; the mod wheel lengthens the tail. M1 boom, M2 octave, M3 drive.")
        .sample (A, "Sub Boom", 0.8f)
        .wave (B, "Sine", 0.0f, 0.12f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .mod (M::Velocity, level (A), 0.2f)
        .env (0, 0.001f, 2.0f, 0.0f, 0.3f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .mono (0.0f, false)
        .dist (DistType::SineFold, 0.3f, 0.6f)
        .macro (0, "BOOM").mod (M::Macro1, level (A), 0.2f)
        .macro (1, "OCTAVE").mod (M::Macro2, level (B), 0.35f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "deep", "long", "hip-hop", "sub", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Soft Boom", "A soft, round boom with no knock: a triangle whose low-pass closes as the note rings on for over two seconds. Hard notes start brighter; the mod wheel keeps it open. M1 tone, M2 tail, M3 warmth.")
        .wave (A, "Triangle").phase (A, 0.0f, 0.0f)
        .filter (0, FT::LP12, 300.0f, 0.05f, 0.0f, 0.5f)
        .env (1, 0.002f, 1.2f, 0.0f, 0.3f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .env (0, 0.005f, 2.5f, 0.0f, 0.4f).envShape (0, 0.0f, -0.2f, -0.4f)
        .mono (0.05f)
        .dist (DistType::Tape, 0.15f, 0.6f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "TAIL").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "WARMTH").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "smooth", "long", "downtempo", "hip-hop", "r&b", "warm", "sub", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Knock Boom", "A punchy sub with the kick built in: a sampled kick, fixed in pitch, over a tuned sine boom dropping into the note. Hard notes knock louder; the mod wheel lengthens the boom. M1 knock, M2 tail, M3 drive.")
        .sample (A, "Kick Punch", 0.5f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.8f).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.04f, 0.0f, 0.04f).mod (M::Env2, pitch (B), st (7.0f))
        .mod (M::Velocity, level (A), 0.4f)
        .env (0, 0.001f, 1.6f, 0.0f, 0.3f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.25f, 0.7f)
        .macro (0, "KNOCK").mod (M::Macro1, level (A), 0.4f)
        .macro (1, "TAIL").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "punchy", "hip-hop", "trap", "sub", "deep", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Crushed Boom", "A crunchy, lo-fi sine boom crushed to a lower sample rate, its pitch dipping at the start. Hard notes crush harder; the mod wheel darkens it. M1 crush, M2 crackle, M3 tail.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (9.0f))
        .noise (NoiseType::Crackle, 0.0f, 0.0f, true)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::ModWheel, cut (0), -oct (2.0f))
        .env (0, 0.001f, 1.8f, 0.0f, 0.3f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.05f)
        .dist (DistType::Downsample, 0.3f, 0.7f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .macro (0, "CRUSH").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "CRACKLE").mod (M::Macro2, pid::NoiseLevel, 0.3f)
        .macro (2, "TAIL").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .tags ({ "lo-fi", "hip-hop", "gritty", "noisy", "vintage", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Sagging Boom", "A warm sine boom, heavily tape-saturated, that lands in tune and then sags a little below the note as it rings. Hard notes sag further; the mod wheel adds tape warmth. M1 sag time, M2 tail, M3 warmth.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.04f, 0.0f, 0.04f).mod (M::Env2, pitch (A), st (8.0f))
        .env (2, 1.5f, 0.0f, 1.0f, 0.5f).envShape (2, 0.4f, 0.0f, 0.0f).modUni (M::Env3, pitch (A), -st (0.8f), M::Velocity)
        .mod (M::Velocity, pid::DistDrive, 0.15f)
        .filter (0, FT::LP12, 260.0f, 0.05f, 0.0f, 0.5f)
        .env (0, 0.001f, 2.4f, 0.0f, 0.4f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.05f)
        .dist (DistType::Tape, 0.5f, 0.9f)
        .mod (M::ModWheel, pid::DistDrive, 0.4f)
        .macro (0, "SAG").mod (M::Macro1, envP (2, EnvP::Attack), 0.2f)
        .macro (1, "TAIL").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "WARMTH").mod (M::Macro3, pid::DistDrive, 0.4f)
        .tags ({ "downtempo", "warm", "long", "lo-fi", "hip-hop", "sub", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Square Boom", "A hollow, buzzy square-wave boom over a sine, under a resonant low-pass that closes as the tail rings out. Hard notes open the filter; the mod wheel adds resonance. M1 cutoff, M2 tail, M3 resonance.")
        .wave (A, "Square").phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.3f)
        .filter (0, FT::LP24, 260.0f, 0.45f, 0.1f, 0.5f)
        .env (1, 0.0005f, 0.8f, 0.0f, 0.3f).mod (M::Env2, cut (0), oct (3.0f))
        .env (2, 0.0005f, 0.04f, 0.0f, 0.04f).mod (M::Env3, pitch (A), st (7.0f))
        .mod (M::Velocity, cut (0), oct (1.5f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .env (0, 0.001f, 2.0f, 0.0f, 0.3f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.05f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "TAIL").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "RESONANCE").mod (M::Macro3, reso (0), 0.35f)
        .tags ({ "hollow", "long", "dry", "hip-hop", "trap", "drill", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Cnoidal Boom", "A cnoidal-wave boom that lands with a drop in pitch: a round sub when played lightly, a sharp crest on every cycle as you play harder. The mod wheel sharpens the crest. M1 crest, M2 tail, M3 knock.")
        .wave (A, "Cnoidal", 0.05f).phase (A, 0.0f, 0.0f)
        .mod (M::Velocity, pos (A), 0.4f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .env (1, 0.0005f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (10.0f))
        .env (0, 0.001f, 2.0f, 0.0f, 0.3f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.05f)
        .dist (DistType::SoftClip, 0.2f, 0.6f)
        .macro (0, "CREST").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "TAIL").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "KNOCK").mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .tags ({ "punchy", "long", "hip-hop", "sub", "deep", "dry", "cnoidal", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Analog mono
    // =========================================================================================
    b.add ("Bass", "Square Squelch", "A squelchy square bass: an envelope scans a resonant square wave, so its built-in resonance sweeps from high to low on every note, with no filter. Hard notes sweep from higher; the mod wheel holds it open. M1 sweep, M2 decay, M3 drive, M4 sub.")
        .wave (A, "Resonant Square", 0.1f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.3f, 0.0f, 0.15f).mod (M::Env2, pos (A), 0.6f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .sub (SubShape::Sine, 0, 0.4f)
        .env (0, 0.002f, 0.5f, 0.6f, 0.1f)
        .mono (0.03f)
        .dist (DistType::Tube, 0.15f, 0.5f)
        .macro (0, "SWEEP").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.4f)
        .tags ({ "analog", "plucky", "dry", "techno", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Nasal Band", "A narrow, nasal bass: a band of harmonics rises as each note begins and settles back, cutting through a busy mix where a sub cannot. Hard notes rise further; aftertouch and the mod wheel lift the band. M1 band, M2 rise time, M3 sub.")
        .wave (A, "Band Sweep", 0.1f).phase (A, 0.0f, 0.0f)
        .env (1, 0.005f, 0.35f, 0.2f, 0.2f).mod (M::Env2, pos (A), 0.4f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, pos (A), 0.35f)
        .mod (M::Aftertouch, pos (A), 0.3f)
        .sub (SubShape::Sine, 0, 0.5f)
        .env (0, 0.003f, 0.5f, 0.8f, 0.12f)
        .mono (0.04f)
        .macro (0, "BAND").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "RISE").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "thin", "hollow", "digital", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Wide Pulse Mono", "A pulse bass whose width drifts slowly, mono and solid below, with a second pulse an octave up spread wide in stereo. Hard notes open the filter; the mod wheel speeds the drift. M1 width, M2 cutoff, M3 upper octave.")
        .wave (A, "Square").warp (A, WarpMode::Pwm, 0.2f).phase (A, 0.0f, 0.0f)
        .wave (B, "Square", 0.0f, 0.3f).warp (B, WarpMode::Pwm, 0.4f).tune (B, 1).unison (B, 3, 0.15f, 0.7f, 0.9f)
        .lfoHz (0, LfoShape::triangle(), 0.35f, LfoMode::Free).mod (M::Lfo1, warpOf (A), 0.2f).mod (M::Lfo1, warpOf (B), 0.2f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LadderLP24, 500.0f, 0.25f, 0.15f, 0.4f)
        .env (1, 0.002f, 0.35f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (2.5f))
        .mod (M::Velocity, cut (0), oct (1.5f))
        .env (0, 0.003f, 0.5f, 0.8f, 0.12f)
        .mono (0.03f)
        .macro (0, "WIDTH").mod (M::Macro1, warpOf (A), 0.4f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "OCTAVE").mod (M::Macro3, level (B), 0.4f)
        .tags ({ "analog", "warm", "wide", "dry", "synthwave", "warp", "unison", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Octave Push", "Two analog saws an octave apart through a 24 dB ladder, a quick filter envelope giving every note of the bass line a push. Hard notes open it more; aftertouch opens it while held; the mod wheel adds resonance. M1 cutoff, M2 resonance, M3 upper saw, M4 decay.")
        .wave (A, "Analog Saw", 0.0f, 1.0f).phase (A, 0.0f, 0.0f)
        .wave (B, "Analog Saw", 0.0f, 0.5f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 320.0f, 0.3f, 0.2f, 0.4f)
        .env (1, 0.001f, 0.22f, 0.15f, 0.15f).mod (M::Env2, cut (0), oct (3.5f))
        .mod (M::Velocity, cut (0), oct (1.5f))
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .env (0, 0.002f, 0.4f, 0.7f, 0.1f)
        .mono (0.02f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.35f)
        .macro (2, "OCTAVE").mod (M::Macro3, level (B), 0.35f)
        .macro (3, "DECAY").mod (M::Macro4, envP (1, EnvP::Decay), 0.2f)
        .tags ({ "analog", "punchy", "dry", "synthwave", "techno", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Square Snap", "A snarling hard-synced square bass whose snarl fades to a plain square as the note holds. Hard notes snarl more; the mod wheel holds the snarl. M1 snarl, M2 snap length, M3 darker.")
        .wave (A, "Sync Square", 0.0f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.15f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.7f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP24, 2500.0f, 0.1f, 0.0f, 0.4f)
        .sub (SubShape::Sine, 0, 0.4f)
        .env (0, 0.002f, 0.35f, 0.5f, 0.1f)
        .mono (0.02f)
        .macro (0, "SNARL").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SNAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "DARK").mod (M::Macro3, cut (0), -oct (2.0f))
        .tags ({ "analog", "plucky", "punchy", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Opening Triangle", "A warm triangle bass that opens into a saw as each note starts and closes again, a bite made by the wave itself, not a filter. Hard notes open further; the mod wheel holds it open. M1 bite, M2 bite length, M3 warmth.")
        .wave (A, "Tri to Saw", 0.05f).phase (A, 0.0f, 0.0f)
        .env (1, 0.003f, 0.3f, 0.1f, 0.2f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, pos (A), 0.3f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .env (0, 0.003f, 0.6f, 0.8f, 0.12f)
        .mono (0.03f)
        .dist (DistType::Tube, 0.1f, 0.5f)
        .macro (0, "BITE").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "WARMTH").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "smooth", "warm", "soft", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Driven Ladder", "A driven analog bass: a saw and a square pushed into a 24 dB ladder filter whose own drive rounds and thickens them. Hard notes open the filter; aftertouch and the mod wheel push the drive. M1 cutoff, M2 filter drive, M3 resonance.")
        .wave (A, "Analog Saw").phase (A, 0.0f, 0.0f)
        .wave (B, "Analog Square", 0.0f, 0.5f).tune (B, 0, 0, -5.0f)
        .filter (0, FT::LadderLP24, 350.0f, 0.35f, 0.6f, 0.4f)
        .env (1, 0.002f, 0.3f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (3.0f))
        .mod (M::Velocity, cut (0), oct (1.5f))
        .mod (M::Aftertouch, driveOf (0), 0.3f)
        .mod (M::ModWheel, driveOf (0), 0.3f)
        .env (0, 0.002f, 0.5f, 0.8f, 0.1f)
        .mono (0.03f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "DRIVE").mod (M::Macro2, driveOf (0), 0.4f)
        .macro (2, "RESONANCE").mod (M::Macro3, reso (0), 0.3f)
        .tags ({ "analog", "gritty", "warm", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Thin Line", "A thin, narrow pulse bass, high-passed so it has almost no low end, made to sit over a separate sub and carry the notes. Hard notes are brighter; the mod wheel narrows the pulse further. M1 width, M2 high-pass, M3 decay.")
        .wave (A, "Pulse Width", 0.7f).phase (A, 0.0f, 0.0f)
        .mod (M::ModWheel, pos (A), 0.25f)
        .filter (0, FT::HP12, 180.0f, 0.1f, 0.0f, 0.6f)
        .filter (1, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (1), oct (1.5f))
        .env (0, 0.002f, 0.3f, 0.5f, 0.08f)
        .mono (0.02f)
        .macro (0, "WIDTH").mod (M::Macro1, pos (A), 0.25f)
        .macro (1, "HIGHPASS").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .tags ({ "thin", "clean", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Building Saw", "A clean saw bass built one harmonic at a time, no filter: each note grows from near a sine as its envelope rises, then eases back. Hard notes build faster; the mod wheel and aftertouch add harmonics. M1 harmonics, M2 build time, M3 sub.")
        .wave (A, "Saw Build", 0.05f).phase (A, 0.0f, 0.0f)
        .env (1, 0.05f, 0.4f, 0.4f, 0.2f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, envP (1, EnvP::Attack), -0.1f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .mod (M::Aftertouch, pos (A), 0.3f)
        .sub (SubShape::Sine, 0, 0.4f)
        .env (0, 0.003f, 0.5f, 0.85f, 0.12f)
        .mono (0.03f)
        .macro (0, "HARMONICS").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "BUILD").mod (M::Macro2, envP (1, EnvP::Attack), 0.2f)
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "clean", "evolving", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Hollow Build", "A dark, hollow square bass built from its odd harmonics a few at a time, shedding them as each note holds. Hard notes start fuller and thin out; the mod wheel fills it in. M1 harmonics, M2 decay, M3 drive.")
        .wave (A, "Square Build", 0.1f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.3f, 0.0f, 0.2f).mod (M::Env2, pos (A), 0.4f, M::Velocity)
        .mod (M::Velocity, pid::DistDrive, 0.15f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .env (0, 0.002f, 0.5f, 0.7f, 0.1f)
        .mono (0.03f)
        .dist (DistType::SoftClip, 0.1f, 0.5f)
        .macro (0, "HARMONICS").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .tags ({ "hollow", "warm", "deep", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Gliding Mono", "An analog saw-and-square mono bass line that slides into every note on a quick glide, legato or not; accents make its resonant filter jump. Aftertouch opens it; the mod wheel adds resonance. M1 cutoff, M2 pluck, M3 resonance.")
        .wave (A, "Saw").phase (A, 0.0f, 0.0f)
        .wave (B, "Square", 0.0f, 0.4f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 240.0f, 0.6f, 0.2f, 0.4f)
        .env (1, 0.002f, 0.25f, 0.1f, 0.2f).mod (M::Env2, cut (0), oct (3.0f))
        .mod (M::Velocity, cut (0), oct (2.0f))
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .env (0, 0.002f, 0.5f, 0.8f, 0.1f)
        .mono (0.09f, true, false)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "PLUCK").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "RESONANCE").mod (M::Macro3, reso (0), 0.35f)
        .tags ({ "analog", "smooth", "dry", "techno", "wavetable", "velocity", "mod-wheel", "aftertouch", "glide", "mono" });

    b.add ("Bass", "Twin Square", "A slowly beating square-wave bass: two detuned squares seven cents apart over a sine, kept narrow so the low end stays mono. Hard notes open the low-pass; the mod wheel speeds the beating. M1 cutoff, M2 beat, M3 sub.")
        .wave (A, "Analog Square").phase (A, 0.0f, 0.0f)
        .wave (B, "Analog Square", 0.0f, 0.8f).tune (B, 0, 0, 7.0f)
        .mod (M::ModWheel, fine (B), ct (10.0f))
        .filter (0, FT::LP24, 600.0f, 0.15f, 0.1f, 0.4f)
        .mod (M::Velocity, cut (0), oct (1.5f))
        .sub (SubShape::Sine, 0, 0.3f)
        .env (0, 0.003f, 0.5f, 0.85f, 0.12f)
        .mono (0.03f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "BEAT").mod (M::Macro2, fine (B), ct (15.0f))
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "analog", "detuned", "warm", "hollow", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Power Bass", "A gritty bass with its fifth and octave stacked into the wave and tube-driven, for rock and electro lines. Hard notes open the filter; aftertouch adds drive; the mod wheel stacks it higher. M1 stack, M2 cutoff, M3 drive.")
        .wave (A, "Power Stack", 0.3f).phase (A, 0.0f, 0.0f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP24, 1800.0f, 0.2f, 0.1f, 0.4f)
        .mod (M::Velocity, cut (0), oct (1.5f))
        .mod (M::Aftertouch, pid::DistDrive, 0.3f)
        .sub (SubShape::Sine, 0, 0.4f)
        .env (0, 0.002f, 0.4f, 0.8f, 0.1f)
        .mono (0.02f)
        .dist (DistType::Tube, 0.55f, 0.85f)
        .macro (0, "STACK").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .tags ({ "gritty", "electro", "aggressive", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Octave Rectifier", "A buzzy rectifier bass: the wave folded up on itself so its octave rings out above the note. Hard notes rectify further; the mod wheel and aftertouch push it. M1 rectify, M2 darker, M3 sub.")
        .wave (A, "Rectifier", 0.2f).phase (A, 0.0f, 0.0f)
        .mod (M::Velocity, pos (A), 0.3f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .mod (M::Aftertouch, pos (A), 0.25f)
        .filter (0, FT::LP24, 3500.0f, 0.15f, 0.0f, 0.4f)
        .sub (SubShape::Sine, 0, 0.5f)
        .env (0, 0.002f, 0.5f, 0.8f, 0.1f)
        .mono (0.03f)
        .macro (0, "RECTIFY").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "DARK").mod (M::Macro2, cut (0), -oct (2.0f))
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "digital", "gritty", "hollow", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Sync Triangle", "A synced-triangle bass for melodic lines, rounder than a synced saw: a gentle sync sweep opens each note, and legato notes slide. Hard notes sweep further; the mod wheel adds vibrato. M1 sync, M2 sweep length, M3 brightness.")
        .wave (A, "Triangle Sync", 0.0f).phase (A, 0.0f, 0.0f)
        .env (1, 0.002f, 0.4f, 0.1f, 0.2f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, pos (A), 0.25f)
        .filter (0, FT::LP12, 3000.0f, 0.05f, 0.0f, 0.4f)
        .env (0, 0.003f, 0.6f, 0.8f, 0.12f)
        .mono (0.07f)
        .wheelVibrato (15.0f, 5.0f)
        .macro (0, "SYNC").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SWEEP").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "BRIGHT").mod (M::Macro3, cut (0), oct (2.0f))
        .tags ({ "smooth", "warm", "soft", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    // =========================================================================================
    // FM and digital
    // =========================================================================================
    b.add ("Bass", "Ratio Bass", "A nasal FM bass on a 3:2 ratio, with a fifth hidden in its hollow tone. An envelope sweeps through the table on each note; hard notes sweep further and the mod wheel holds it bright. M1 depth, M2 decay, M3 sub.")
        .wave (A, "FM 3-2", 0.1f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.3f, 0.1f, 0.2f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .sub (SubShape::Sine, 0, 0.5f)
        .env (0, 0.002f, 0.5f, 0.8f, 0.1f)
        .mono (0.02f)
        .macro (0, "DEPTH").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "digital", "hollow", "dry", "electro", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Clang Bass", "A metallic 7:1 FM bass that strikes with a clang, then dies back to a plain tone. Hard notes clang more; aftertouch brings the clang back while held; the mod wheel keeps some of it. M1 clang, M2 clang length, M3 drive.")
        .wave (A, "FM 7-1", 0.0f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.12f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.6f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::Aftertouch, pos (A), 0.35f)
        .mod (M::ModWheel, pos (A), 0.3f)
        .sub (SubShape::Sine, 0, 0.5f)
        .env (0, 0.002f, 0.45f, 0.6f, 0.1f)
        .mono (0.02f)
        .dist (DistType::SoftClip, 0.15f, 0.5f)
        .macro (0, "CLANG").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "metallic", "digital", "electro", "punchy", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Feedback Bass", "A feedback FM bass: each held note starts as a sine and tears toward a saw over about a quarter of a second. Hard notes tear further; the mod wheel adds feedback. M1 feedback, M2 tear time, M3 darker.")
        .wave (A, "FM Feedback", 0.05f).phase (A, 0.0f, 0.0f)
        .env (1, 0.25f, 0.5f, 0.7f, 0.2f).mod (M::Env2, pos (A), 0.7f)
        .mod (M::Velocity, pos (A), 0.25f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP24, 4000.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.002f, 0.5f, 0.85f, 0.1f)
        .mono (0.02f)
        .macro (0, "FEEDBACK").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "TEAR").mod (M::Macro2, envP (1, EnvP::Attack), 0.2f)
        .macro (2, "DARK").mod (M::Macro3, cut (0), -oct (2.0f))
        .tags ({ "digital", "aggressive", "gritty", "dry", "dubstep", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Round FM", "A round FM bass, its modulator an octave up for a woody body and a soft knock. Hard notes knock harder; the mod wheel adds body. M1 body, M2 knock length, M3 shorter.")
        .wave (A, "FM Octave", 0.1f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.08f, 0.0f, 0.08f).mod (M::Env2, pos (A), 0.5f, M::Velocity)
        .mod (M::Velocity, pos (A), 0.15f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .sub (SubShape::Sine, 0, 0.4f)
        .env (0, 0.002f, 0.6f, 0.7f, 0.12f)
        .mono (0.03f)
        .macro (0, "BODY").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "KNOCK").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "warm", "digital", "dry", "house", "r&b", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Cascade Bass", "An FM growl bass: three operators in a cascade, denser as each note's envelope rises, settling into a tight buzz. Hard notes get denser; aftertouch adds growl while held; the mod wheel opens the filter. M1 density, M2 rise time, M3 cutoff.")
        .wave (A, "FM Cascade", 0.1f).phase (A, 0.0f, 0.0f)
        .env (1, 0.01f, 0.35f, 0.2f, 0.2f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::Aftertouch, pos (A), 0.3f)
        .filter (0, FT::LP24, 1500.0f, 0.15f, 0.0f, 0.4f)
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .sub (SubShape::Sine, 0, 0.5f)
        .env (0, 0.002f, 0.5f, 0.8f, 0.1f)
        .mono (0.03f)
        .macro (0, "DENSITY").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "RISE").mod (M::Macro2, envP (1, EnvP::Attack), 0.15f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .tags ({ "digital", "aggressive", "dubstep", "gritty", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Phase Bend Bass", "A dark phase-distortion bass: bending the wave's phase gives a resonant peak that sweeps down through each note, like a filter without one. Hard notes sweep from higher; the mod wheel holds it up. M1 bend, M2 sweep length, M3 sub.")
        .wave (A, "Phase Distortion", 0.0f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.25f, 0.05f, 0.15f).mod (M::Env2, pos (A), 0.7f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .sub (SubShape::Sine, 0, 0.4f)
        .env (0, 0.002f, 0.45f, 0.6f, 0.1f)
        .mono (0.02f)
        .macro (0, "BEND").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SWEEP").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "digital", "plucky", "dry", "electro", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Two Op Punch", "A two-operator FM bass with the modulator at three times the pitch: a nasal attack that settles into a woody tone. Hard notes punch harder; the mod wheel keeps some punch in the held note. M1 index, M2 punch length, M3 ratio.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.08f)
        .env (1, 0.001f, 0.12f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.4f)
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .mod (M::ModWheel, xmodOf (A), 0.2f)
        .env (0, 0.002f, 0.5f, 0.75f, 0.1f)
        .mono (0.02f)
        .macro (0, "INDEX").mod (M::Macro1, xmodOf (A), 0.3f)
        .macro (1, "PUNCH").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "RATIO").mod (M::Macro3, pitch (B), st (7.0f))
        .tags ({ "punchy", "dry", "electro", "fm", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Folded Sine", "A hollow bass: a sine folded back into harmonics by a wavefolder, harder notes folding it more, then steady while held. The mod wheel and aftertouch fold it further. M1 fold, M2 darker, M3 sub.")
        .wave (A, "Wavefolder", 0.1f).phase (A, 0.0f, 0.0f)
        .mod (M::Velocity, pos (A), 0.35f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .mod (M::Aftertouch, pos (A), 0.3f)
        .filter (0, FT::LP24, 2000.0f, 0.1f, 0.0f, 0.4f)
        .sub (SubShape::Sine, 0, 0.5f)
        .env (0, 0.002f, 0.5f, 0.85f, 0.1f)
        .mono (0.03f)
        .macro (0, "FOLD").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "DARK").mod (M::Macro2, cut (0), -oct (2.0f))
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "digital", "aggressive", "hollow", "gritty", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Soft Fold", "A gently folded triangle bass, round at rest, whose fold blooms at each attack, more on hard notes or with the mod wheel. M1 fold, M2 bloom length, M3 warmth.")
        .wave (A, "Triangle Fold", 0.05f).phase (A, 0.0f, 0.0f)
        .env (1, 0.003f, 0.4f, 0.2f, 0.2f).mod (M::Env2, pos (A), 0.3f, M::Velocity)
        .mod (M::Velocity, pos (A), 0.15f)
        .mod (M::ModWheel, pos (A), 0.45f)
        .env (0, 0.003f, 0.6f, 0.85f, 0.12f)
        .mono (0.04f)
        .dist (DistType::Tape, 0.1f, 0.5f)
        .macro (0, "FOLD").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "BLOOM").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "WARMTH").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "warm", "smooth", "soft", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Folded Pluck", "A folded-saw bass that snaps out buzzy on each attack, then settles into a plain saw under a closing filter. Hard notes snap harder; the mod wheel lengthens the snap. M1 fold, M2 snap length, M3 cutoff.")
        .wave (A, "Saw Fold", 0.0f).phase (A, 0.0f, 0.0f)
        .filter (0, FT::LP24, 600.0f, 0.2f, 0.0f, 0.4f)
        .env (1, 0.001f, 0.15f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.6f).mod (M::Env2, cut (0), oct (2.5f))
        .mod (M::Velocity, pos (A), 0.25f)
        .mod (M::ModWheel, envP (1, EnvP::Decay), 0.15f)
        .sub (SubShape::Sine, 0, 0.4f)
        .env (0, 0.001f, 0.35f, 0.3f, 0.1f)
        .mono (0.02f)
        .macro (0, "FOLD").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SNAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.5f))
        .tags ({ "digital", "plucky", "punchy", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Odd and Even", "A bass that drifts slowly between hollow, square-like odd harmonics and nasal even ones with an octave feel; the mod wheel moves it too. Hard notes start nearer the even side. M1 odd to even, M2 drift speed, M3 sub.")
        .wave (A, "Odd Even", 0.2f).phase (A, 0.0f, 0.0f)
        .mod (M::ModWheel, pos (A), 0.6f)
        .mod (M::Velocity, pos (A), 0.2f)
        .lfoHz (0, LfoShape::triangle(), 0.2f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.1f)
        .filter (0, FT::LP24, 1800.0f, 0.1f, 0.0f, 0.4f)
        .sub (SubShape::Sine, 0, 0.4f)
        .env (0, 0.003f, 0.5f, 0.85f, 0.12f)
        .mono (0.03f)
        .macro (0, "ODD-EVEN").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "DRIFT").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "hollow", "evolving", "digital", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Moving Peak", "A talking bass: a single resonant peak, moved by an envelope, sweeps through the harmonics on every note. Aftertouch moves the peak while held; hard notes start higher; the mod wheel lifts it. M1 peak, M2 peak envelope, M3 sub.")
        .wave (A, "Reso Window", 0.1f).phase (A, 0.0f, 0.0f)
        .env (1, 0.005f, 0.5f, 0.2f, 0.2f).mod (M::Env2, pos (A), 0.4f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::Aftertouch, pos (A), 0.4f)
        .mod (M::ModWheel, pos (A), 0.3f)
        .sub (SubShape::Sine, 0, 0.5f)
        .env (0, 0.003f, 0.5f, 0.85f, 0.1f)
        .mono (0.04f)
        .macro (0, "PEAK").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "ENVELOPE").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "SUB").mod (M::Macro3, pid::SubLevel, 0.4f)
        .tags ({ "digital", "evolving", "dry", "electro", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Zap Bass", "A laser-zap bass: a quick downward chirp on every attack, then a steady tone with a sine under it. Hard notes zap longer; the mod wheel lengthens the zap too. M1 zap, M2 zap length, M3 drive.")
        .wave (A, "Chirp", 0.0f).phase (A, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.06f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (24.0f)).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.05f)
        .mod (M::ModWheel, envP (1, EnvP::Decay), 0.1f)
        .sub (SubShape::Sine, 0, 0.6f)
        .env (0, 0.001f, 0.4f, 0.6f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.15f, 0.5f)
        .macro (0, "ZAP").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (1, EnvP::Decay), 0.1f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "digital", "punchy", "dry", "electro", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Sequence - hold a key
    // =========================================================================================
    b.add ("Sequence", "Gallop Bass", "A galloping square-and-saw bass over a sine: hold a note for a hit, a rest and two quick hits, the filter popping open on the first. Hard notes open it more; the mod wheel adds drive. M1 cutoff, M2 resonance, M3 drive.")
        .wave (A, "Square").phase (A, 0.0f, 0.0f)
        .wave (B, "Saw", 0.0f, 0.5f).tune (B, 0, 0, 6.0f)
        .sub (SubShape::Sine, 0, 0.4f)
        .filter (0, FT::LP24, 500.0f, 0.25f, 0.1f, 0.4f)
        .seq (0, { 1, -1, 1, 1 }, Sixteenth, SeqMode::Trigger)
        .amp (0.5f).modBi (M::Seq1, pid::AmpLevel, 0.5f)
        .seq (1, { 1, -1, -0.4f, -0.4f }, Sixteenth, SeqMode::Trigger).mod (M::Seq2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.5f))
        .env (0, 0.002f, 0.3f, 1.0f, 0.1f)
        .mono (0.0f)
        .dist (DistType::Tube, 0.2f, 0.6f)
        .mod (M::ModWheel, pid::DistDrive, 0.4f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.35f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .tags ({ "rhythmic", "electro", "synthwave", "punchy", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });
}

} // namespace cnoidal::bank
