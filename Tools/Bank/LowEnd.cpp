// Factory pack "Low End": subs, long booming basses, analog mono basses and FM basses, plus two
// bass lines held by the step sequencer. It is written to docs/preset-style-guide.md: every bass
// stays mono at the bottom, answers velocity and the mod wheel, and promises no real instrument.
// It also plays parts of the engine no sound used yet: the Clipped Sine, Cnoidal Fold, Resonant
// Square, Band Sweep, Sync Square, Tri to Saw, Saw Build, Square Build, Power Stack, Rectifier,
// Triangle Sync, FM 3-2, FM 7-1, FM Feedback, FM Octave, FM Cascade, Phase Distortion,
// Wavefolder, Triangle Fold, Saw Fold, Odd Even, Reso Window and Chirp tables, the Sub Boom and
// Kick Punch samples, and the tags clean, smooth, long, thin, gritty, hip-hop, lo-fi and downtempo.
//
// The brief, one line per sound:
//   Subs       Clean Floor (a pure sine and a click), Soft Triangle Sub (a triangle that opens
//              when played hard), Clipped Sub (a sine clipped flatter), Folding Cnoidal (a sub
//              that folds into cnoidal crests), Sub and Fifth (a fifth and octave for small
//              speakers), Swelling Sub (a slow swell for breakdowns), Breathing Sub (octaves that
//              breathe over a still floor), Rumble Floor (low noise moving with the note),
//              Sliding Sub (a legato slide), Pocket Sub (short and punchy, out of the kick's way)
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
//   Sequence   Rolling Sixteenths (a techno roll held on one key), Gallop Bass (an eighth and two
//              sixteenths)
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
    b.add ("Bass", "Clean Floor", "A pure sine sub with nothing added: no drive, no filter, only a short blip of pitch at the front so it lands on time. Play hard for more blip; the mod wheel adds a quiet sine an octave up so it reads on small speakers. M1 click, M2 octave, M3 shorter.")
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
        .tags ({ "sub", "clean", "deep", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Soft Triangle Sub", "A triangle-wave sub, a little brighter than a sine, through a gentle low-pass that opens the harder you play. The mod wheel and aftertouch open it further. M1 tone, M2 drive, M3 shorter.")
        .wave (A, "Triangle").phase (A, 0.0f, 0.0f)
        .filter (0, FT::LP12, 220.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.5f))
        .mod (M::ModWheel, cut (0), oct (2.5f))
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .env (0, 0.002f, 0.7f, 0.8f, 0.12f)
        .mono (0.03f)
        .dist (DistType::SoftClip, 0.0f, 0.6f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.5f)
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "sub", "smooth", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Clipped Sub", "A sine sub clipped flatter the harder you play, so it grows a warm buzz on top while the floor stays round. The mod wheel clips it further. M1 clip, M2 darker, M3 shorter.")
        .wave (A, "Clipped Sine", 0.35f).phase (A, 0.0f, 0.0f)
        .mod (M::Velocity, pos (A), 0.4f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP24, 2000.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.003f, 0.6f, 0.9f, 0.12f)
        .mono (0.04f)
        .macro (0, "CLIP").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "DARK").mod (M::Macro2, cut (0), -oct (2.0f))
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "sub", "warm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Folding Cnoidal", "A sub from the folding cnoidal table: round at rest, folding into a train of crests as the mod wheel or aftertouch rises. Hard notes start folded and relax back. M1 fold, M2 relax time, M3 drive.")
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
        .tags ({ "sub", "cnoidal", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Sub and Fifth", "A sine sub with a soft fifth and octave above it, so the note is heard on laptop speakers while the floor stays pure. The mod wheel brings the fifth up; hard notes add more of the octave. M1 fifth, M2 octave, M3 shorter.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .wave (C, "Sine", 0.0f, 0.15f).tune (C, 1).phase (C, 0.0f, 0.0f)
        .mod (M::ModWheel, level (B), 0.3f)
        .mod (M::Velocity, level (C), 0.25f)
        .env (0, 0.003f, 0.6f, 0.85f, 0.12f)
        .mono (0.03f)
        .macro (0, "FIFTH").mod (M::Macro1, level (B), 0.35f)
        .macro (1, "OCTAVE").mod (M::Macro2, level (C), 0.35f)
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "sub", "clean", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Swelling Sub", "A sub that swells in and hangs on, for breakdowns and long notes under a pad. Soft notes swell slower; the mod wheel adds a slow tremolo. M1 swell time, M2 warmth, M3 tail.")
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
        .tags ({ "sub", "soft", "long", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Breathing Sub", "A sub on the sine-octaves table whose upper octaves breathe in and out slowly, so a held note moves while the floor stays still. Hard notes start with more octaves; the mod wheel speeds the breath. M1 octaves, M2 breath speed, M3 drive.")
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
        .tags ({ "sub", "evolving", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Rumble Floor", "A sine sub with a band of low brown noise under it, a rumble that follows the note while the sine skips the filter. Hard notes rumble more; the mod wheel opens the rumble into a growl. M1 rumble, M2 cutoff, M3 shorter.")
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
        .tags ({ "sub", "dark", "noisy", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Sliding Sub", "A sine and triangle sub that slides between notes played legato, slowly enough to hear the bend. Hard notes have more triangle; the mod wheel adds a slow vibrato. M1 brightness, M2 vibrato speed, M3 shorter.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.3f).phase (B, 0.0f, 0.0f)
        .mod (M::Velocity, level (B), 0.25f)
        .wheelVibrato (15.0f, 4.5f)
        .env (0, 0.004f, 0.6f, 0.9f, 0.15f)
        .mono (0.18f)
        .macro (0, "BRIGHT").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "VIBRATO").mod (M::Macro2, lfoRate (3), rateX2)
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.6f)
        .tags ({ "sub", "smooth", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Pocket Sub", "A short, punchy sub for house: a quick drop in pitch at the front and a fast decay that keeps it out of the kick's way. Hard notes punch longer; the mod wheel lengthens the note. M1 punch, M2 decay, M3 grit.")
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
        .tags ({ "sub", "punchy", "short", "house", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Booms: long, pitched sub basses for trap and hip-hop
    // =========================================================================================
    b.add ("Bass", "Long Boom", "A long, booming sub bass for trap and hip-hop: a drop in pitch at the front, tube saturation, and a tail that rings for seconds. Notes played legato slide. Hard notes knock longer; the mod wheel adds drive. M1 tail, M2 knock, M3 drive.")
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
        .tags ({ "long", "deep", "hip-hop", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Slide Boom", "A driven boom for trap slides: every note glides from the last, legato or not, and tube drive gives it a buzzing edge that cuts through. Hard notes are dirtier; the mod wheel opens the low-pass. M1 drive, M2 tone, M3 tail.")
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
        .tags ({ "hip-hop", "gritty", "long", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Hard Boom", "A boom pushed into hard clipping, close to a square at the top of each note and softening as it rings. Hard notes clip harder; the mod wheel and aftertouch bring in a rectified layer that rings an octave up. M1 clip, M2 octave grit, M3 tail.")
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
        .tags ({ "dirty", "aggressive", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Rolling Boom", "The sampled sub boom played up and down the keys as a bass, folded by a sine shaper until it buzzes, with a sine an octave up for small speakers. Hard notes boom louder; the mod wheel lengthens the tail. M1 boom, M2 octave, M3 drive.")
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
        .tags ({ "deep", "long", "sample", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Soft Boom", "A soft, round boom with no knock: a triangle through a low-pass that closes as the note rings, for slow hip-hop and downtempo. Hard notes start brighter; the mod wheel keeps it open. M1 tone, M2 tail, M3 warmth.")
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
        .tags ({ "smooth", "long", "downtempo", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Knock Boom", "A sub bass with a kick's knock on the front: the sampled punchy kick, fixed in pitch, over a tuned sine boom, so one key gives both. Hard notes knock louder; the mod wheel lengthens the boom. M1 knock, M2 tail, M3 drive.")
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
        .tags ({ "punchy", "hip-hop", "sample", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Crushed Boom", "A boom crushed to a lower sample rate, with crackle on top, for lo-fi beats. Hard notes crush harder; the mod wheel darkens it. M1 crush, M2 crackle, M3 tail.")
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
        .tags ({ "lo-fi", "hip-hop", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Sagging Boom", "A boom that sags: it lands in tune, then the pitch sinks a little below the note as it rings, like tape slowing down. Hard notes sag further; the mod wheel adds tape warmth. M1 sag time, M2 tail, M3 warmth.")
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
        .tags ({ "downtempo", "warm", "long", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Square Boom", "A boom from a square wave over a sine, under a low-pass that closes as the tail rings out: hollower and buzzier than a sine boom. Hard notes open the filter; the mod wheel adds resonance. M1 cutoff, M2 tail, M3 resonance.")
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
        .tags ({ "hollow", "long", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Cnoidal Boom", "A boom from the cnoidal wave: a round sub when played softly, a sharp crest on every cycle when played hard, with a drop in pitch at the front. The mod wheel sharpens the crest. M1 crest, M2 tail, M3 knock.")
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
        .tags ({ "cnoidal", "punchy", "long", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Analog mono
    // =========================================================================================
    b.add ("Bass", "Square Squelch", "A square bass whose built-in resonance sweeps down through each note: the resonant-square table scanned by an envelope, with no filter. Hard notes sweep from higher; the mod wheel holds it open. M1 sweep, M2 decay, M3 drive, M4 sub.")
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
        .tags ({ "analog", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Nasal Band", "A narrow, nasal bass from the band-sweep table: a band of harmonics rises through each note and settles, cutting through a busy mix where a sub cannot. Hard notes rise further; aftertouch and the mod wheel lift the band. M1 band, M2 rise time, M3 sub.")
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
        .tags ({ "thin", "hollow", "wavetable", "velocity", "mod-wheel", "aftertouch" });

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
        .tags ({ "analog", "warm", "warp", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Octave Push", "Two saws an octave apart through a 24 dB ladder with a quick filter envelope, the push of a mono bass line. Hard notes open it more; aftertouch opens it while held; the mod wheel adds resonance. M1 cutoff, M2 resonance, M3 upper saw, M4 decay.")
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
        .tags ({ "analog", "punchy", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Square Snap", "A plucked bass from the synced-square table: each note starts with a bright synced snarl that falls back to a plain square. Hard notes snarl more; the mod wheel holds the snarl. M1 snarl, M2 snap length, M3 darker.")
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
        .tags ({ "analog", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Opening Triangle", "A soft triangle bass that opens into a saw as each note starts and closes again: a gentle bite with no filter in the way. Hard notes open further; the mod wheel holds it open. M1 bite, M2 bite length, M3 warmth.")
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
        .tags ({ "smooth", "warm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Driven Ladder", "A saw and square driven hard into a 24 dB ladder filter; the drive inside the filter rounds and thickens it. Hard notes open the filter; aftertouch and the mod wheel push the drive. M1 cutoff, M2 filter drive, M3 resonance.")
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
        .tags ({ "analog", "gritty", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Thin Line", "A thin, narrow pulse bass with almost no low end, made to sit over a separate sub or a kick and give the line its notes. Hard notes are brighter; the mod wheel narrows the pulse further. M1 width, M2 high-pass, M3 decay.")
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
        .tags ({ "thin", "clean", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Building Saw", "A saw built up one harmonic at a time: each note starts near a sine and grows harmonics as its envelope rises, a filter sweep with no filter in it. Hard notes build faster; the mod wheel and aftertouch add harmonics. M1 harmonics, M2 build time, M3 sub.")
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
        .tags ({ "clean", "evolving", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Hollow Build", "A square built from its odd harmonics a few at a time: hollow and woody at the bottom of the table, buzzing at the top. Hard notes start fuller and thin out; the mod wheel fills it in. M1 harmonics, M2 decay, M3 drive.")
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
        .tags ({ "hollow", "warm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Gliding Mono", "A mono saw and square line that glides into every note, legato or not, with accents on hard notes: the filter jumps up and the glide is heard between each pair. Aftertouch opens it; the mod wheel adds resonance. M1 cutoff, M2 pluck, M3 resonance.")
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
        .tags ({ "analog", "smooth", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Twin Square", "Two square waves a few cents apart, beating slowly against each other over a sine, kept narrow so the low end stays mono. Hard notes open the low-pass; the mod wheel speeds the beating. M1 cutoff, M2 beat, M3 sub.")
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
        .tags ({ "analog", "detuned", "warm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Power Bass", "A bass with its fifth and octave stacked into the wave: gritty and wide in the mids, for rock and electro lines. Hard notes open the filter; aftertouch adds drive; the mod wheel stacks it higher. M1 stack, M2 cutoff, M3 drive.")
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
        .tags ({ "gritty", "electro", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Octave Rectifier", "A bass from the rectifier table: the wave folded up on itself so its octave rings out over the note, hollow and buzzy. Hard notes rectify further; the mod wheel and aftertouch push it. M1 rectify, M2 darker, M3 sub.")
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
        .tags ({ "digital", "gritty", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Sync Triangle", "A soft, synced triangle for melodic lines: a gentle sync sweep at the start of each note, rounder than a synced saw, and a slide between notes played legato. Hard notes sweep further; the mod wheel adds vibrato. M1 sync, M2 sweep length, M3 brightness.")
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
        .tags ({ "smooth", "warm", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // FM and digital
    // =========================================================================================
    b.add ("Bass", "Ratio Bass", "A bass from the 3:2 FM table: a hollow, slightly reedy tone with a fifth hidden in it. An envelope sweeps through the table on each note; hard notes sweep further and the mod wheel holds it bright. M1 depth, M2 decay, M3 sub.")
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
        .tags ({ "digital", "hollow", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Clang Bass", "A metallic FM bass from the 7:1 table: a clang at the front of every note that falls into a plain tone. Hard notes clang more; aftertouch brings the clang back while held; the mod wheel keeps some of it. M1 clang, M2 clang length, M3 drive.")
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
        .tags ({ "metallic", "digital", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Feedback Bass", "An FM bass with the operator fed back on itself: each held note starts as a sine and tears toward a saw over a quarter of a second. Hard notes tear further; the mod wheel adds feedback. M1 feedback, M2 tear time, M3 darker.")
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
        .tags ({ "digital", "aggressive", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Round FM", "A round FM bass from the octave table: the modulator an octave up gives a woody body with a soft knock. Hard notes knock harder; the mod wheel adds body. M1 body, M2 knock length, M3 shorter.")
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
        .tags ({ "warm", "digital", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Cascade Bass", "Three FM operators in a cascade as a bass: a growl that gets denser as each note's envelope rises, settling into a tight buzz. Hard notes get denser; aftertouch adds growl while held; the mod wheel opens the filter. M1 density, M2 rise time, M3 cutoff.")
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
        .tags ({ "digital", "aggressive", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Phase Bend Bass", "A phase-distortion bass: the wave's phase bent so a resonant peak sweeps down through each note, like a filter without one. Hard notes sweep from higher; the mod wheel holds it up. M1 bend, M2 sweep length, M3 sub.")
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
        .tags ({ "digital", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Two Op Punch", "Two-operator FM with the modulator at three times the pitch: a nasal, punchy attack that settles into a woody tone. Hard notes punch harder; the mod wheel keeps some punch in the held note. M1 index, M2 punch length, M3 ratio.")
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
        .tags ({ "fm", "punchy", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Folded Sine", "A bass from the wavefolder table: a sine folded back on itself into bright, hollow harmonics, more the harder you play. The mod wheel and aftertouch fold it further. M1 fold, M2 darker, M3 sub.")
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
        .tags ({ "digital", "aggressive", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Soft Fold", "A triangle folded gently: warm and rounded at rest, with a soft fold that blooms at the start of hard notes and whenever the mod wheel pushes it. M1 fold, M2 bloom length, M3 warmth.")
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
        .tags ({ "warm", "smooth", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Folded Pluck", "A plucked bass from the folded-saw table: each note snaps out folded and bright, then decays into a plain saw under a closing filter. Hard notes snap harder; the mod wheel lengthens the snap. M1 fold, M2 snap length, M3 cutoff.")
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
        .tags ({ "digital", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Odd and Even", "A bass that moves between odd harmonics only, hollow like a square, and even ones, nasal with an octave feel: the mod wheel moves it, and a slow drift keeps it alive. Hard notes start nearer the even side. M1 odd to even, M2 drift speed, M3 sub.")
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
        .tags ({ "hollow", "evolving", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Moving Peak", "A bass from the resonant-window table: a single resonant peak moves up through the harmonics, a talking sweep. Aftertouch moves the peak while held; hard notes start higher; the mod wheel lifts it. M1 peak, M2 peak envelope, M3 sub.")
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
        .tags ({ "digital", "evolving", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Zap Bass", "A bass that starts with a quick downward chirp, a laser zap at the front of each note, then settles to a plain tone over a sine. Hard notes zap longer; the mod wheel lengthens the zap too. M1 zap, M2 zap length, M3 drive.")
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
        .tags ({ "digital", "punchy", "electro", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Sequence - hold a key
    // =========================================================================================
    b.add ("Sequence", "Rolling Sixteenths", "Hold a note: a rolling techno bass in sixteenths, the step sequencer leaving each beat's first step to the kick, with a softer ghost step and an accent that opens the filter. Hard notes open it more; the mod wheel smooths the steps. M1 cutoff, M2 resonance, M3 smoothing.")
        .wave (A, "Analog Saw").phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.5f)
        .filter (0, FT::LadderLP24, 300.0f, 0.35f, 0.2f, 0.4f)
        .seq (0, { -1, 1, 0.4f, 1 }, Sixteenth, SeqMode::Trigger)
        .amp (0.5f).modBi (M::Seq1, pid::AmpLevel, 0.5f)
        .seq (1, { -1, 1, -0.5f, 0.3f }, Sixteenth, SeqMode::Trigger).mod (M::Seq2, cut (0), oct (1.5f))
        .env (1, 0.001f, 0.08f, 0.0f, 0.05f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.5f))
        .mod (M::ModWheel, seqParam (0, SeqP::Glide), 0.4f)
        .env (0, 0.002f, 0.3f, 1.0f, 0.1f)
        .mono (0.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.35f)
        .macro (2, "SMOOTH").mod (M::Macro3, seqParam (0, SeqP::Glide), 0.5f)
        .tags ({ "sequencer", "techno", "rhythmic", "wavetable", "velocity", "mod-wheel" });

    b.add ("Sequence", "Gallop Bass", "Hold a note: a galloping bass, a short hit, a rest and two quick hits over and over, with the filter snapping open on each first hit. Hard notes open it more; the mod wheel adds drive. M1 cutoff, M2 resonance, M3 drive.")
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
        .tags ({ "sequencer", "rhythmic", "electro", "wavetable", "velocity", "mod-wheel" });
}

} // namespace cnoidal::bank
