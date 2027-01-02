// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Concrete & Steel", pack 7 of docs/presets-500-plan.md: the hard, cold and metallic
// end of electronic music (industrial and its rhythmic, hard-techno, noise, cold and dark
// offshoots, post-punk and minimal synth), with the rap that borrows from it. Its genre words
// stay in the tags and notes; no name carries one.
//
// The pack leans on what the bank had barely touched: the Shifter, the Resonator (FOLLOW Keys),
// ring and amplitude modulation, the Notch and Comb - filters, Blue and Digital noise, and the
// Mains Hum sample, made for it (Source/Engine/TextureFactory.cpp). Industrial does not mean
// small: every metal sound has weight under it (a thump, a sub, a low resonance), every bass a
// clean mono floor, and the crushed, rectified and folded sounds sit on a full layer. Nothing is
// washed out: the long tails are the drums', the FX's and the two sounds whose role is a tail
// (Metal Slam's bunker, Girder Hit's ring), and on the rest M3 and M4 add time and space from dry.
//
// The brief, one line per sound (the plan's table):
//   Bass      Machine Bass (rolling sixteenths, accent every fourth step: an LFO a beat long, not
//             S1, so ASK can start from it), Steel Sub (a sub whose
//             dark, gated rumble stops with the note), Cold Bass (a pulse over a sine, deep chorus
//             above 200 Hz), Grinder (a ring-modulated saw, inharmonic)
//   Drums     Anvil (FM 7-2, Bowed Metal and the Resonator), Girder Hit (Metal Scrape into a low
//             Comb -), Rumble Kick (the Kick sample into a distorted, low-passed reverb), Clatter
//             (dense, short granular Metal Scrape), Piston (noise through a falling Notch)
//   Texture   Noise Wall (brown and blue noise through Rectify and Multiband), Factory Floor (metal
//             gated at 1/8 over Mains Hum, through the Shifter), Cooling Tower (sines 0.3 Hz apart,
//             wind), Wire Feedback (self-FM into the Resonator, the wheel brings the howl)
//   Lead      Frost Line (chorused pulse), Sneer Lead (square through Ladder HP24), Mourning Line
//             (detuned saw through a Flanger), Clang Lead (the Shifter at +13 Hz)
//   Pad       Rust Pad (a resonant comb sheen), Bunker (brown noise and a saw drone, a Notch
//             sweeping), Dead Channel (Digital noise through a Formant filter over a minor drone)
//   Sequence  Assembly Line (metal clanks, S1 levels and S2 scatter), Rivet Gun (1/32 ratchets),
//             Tom March (the Tom Low sample in eighths, S1 sets each step's pitch)
//   FX        Power Surge (an AM buzz on the Mains Hum rising through Rectify, then cut), Metal
//             Slam (the Impact sample, the Resonator, a long dark reverb 50 ms late)
//
// Machine Bass is a flagged sound (the owner dropped a rolling-sixteenths bass before): built to be
// judged. The sequences play rhythm, roots and octaves only; no tune is baked in.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // One step of a gate: full at once, falling a little, then shut for the rest of the step.
    LfoShape gate (float open)
    {
        LfoShape s;
        s.add (0.0f, 1.0f, -0.3f);
        s.add (open, 0.7f);
        s.add (open + 0.06f, 0.0f);
        s.add (1.0f, 0.0f);
        return s;
    }

    // The accent: up for the first sixteenth of every beat, down for the other three.
    LfoShape accent()
    {
        LfoShape s;
        s.add (0.0f, 1.0f);
        s.add (0.25f, 1.0f);
        s.add (0.25f, 0.0f);
        s.add (1.0f, 0.0f);
        return s;
    }

    // A hit: full at once, falling away over the step (curve: how fast it falls).
    LfoShape hit (float curve)
    {
        LfoShape s;
        s.add (0.0f, 1.0f, -curve);
        s.add (1.0f, 0.0f);
        return s;
    }
}

void addConcreteSteel (Bank& b)
{
    b.pack ("Concrete & Steel");

    // =========================================================================================
    // Bass: a clean mono floor under every one, no reverb but Steel Sub's gated rumble
    // =========================================================================================
    b.add ("Bass", "Machine Bass", "A hard, dry bass that rolls in sixteenths by itself: a saw through a ladder low-pass over a sine an octave down, the filter snapping on every step and the first of every four hit harder, for EBM, industrial, hard techno and dark rap. Hold a note for as long as it should roll and change roots on the beat; it keeps time with the song, and hard notes open it further. M1 tone, M2 drive, M3 step length, M4 sub; the mod wheel opens the filter.")
        .wave (A, "Saw", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Saw", 0.0f, 0.45f).tune (B, 0, 0, 6.0f).phase (B, 0.3f, 0.0f)
        .sub (SubShape::Sine, -1, 0.6f)
        .filter (0, FT::LadderLP24, 420.0f, 0.35f, 0.25f, 0.4f)
        .lfo (0, gate (0.6f), Sixteenth, LfoMode::Trigger)
        .lfo (1, hit (0.6f), Sixteenth, LfoMode::Trigger)
        .lfo (3, accent(), Quarter, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 0.85f).modUni (M::Lfo4, pid::AmpLevel, 0.15f, M::Lfo1)
        .modUni (M::Lfo2, cut (0), oct (1.6f))
        .modUni (M::Lfo4, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.3f, 1.0f, 0.08f)
        .mono (0.0f, true)
        .dist (DistType::Tube, 0.55f, 0.8f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::AmpLevel, 0.18f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.3f)
        .tags ({ "industrial", "techno", "hip-hop", "rhythmic", "aggressive", "dry", "analog", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Steel Sub", "A hard, distorted sub that rumbles: a sine with a knock at the front, its short, dark reverb kept above 200 Hz and cut the moment the note ends, the way hard techno gates its rumble, for industrial, hard techno and dark rap. Play short notes on the roots and let each one go before the next; the rumble swells under a held note and never smears into the next. M1 tone, M2 rumble, M3 length, M4 sub; hard notes knock and drive harder, and the mod wheel opens the top.")
        .wave (A, "Sine", 0.0f, 1.0f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.35f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.0f)
        .env (1, 0.0005f, 0.04f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (9.0f)).mod (M::Env2, pitch (B), st (9.0f))
        .filter (0, FT::LP24, 1100.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.001f, 1.6f, 0.7f, 0.12f)
        .mono (0.0f, true)
        .reverb (0.0f, 0.6f, 0.35f, 0.75f).reverbTone (200.0f, 2400.0f, 12.0f, 0.0f)
        .modUni (M::Env1, pid::ReverbMix, 0.3f)
        .dist (DistType::Tube, 0.5f, 0.75f, 0.6f)
        .fxFirst ({ Fx::Reverb, Fx::Distortion })
        .stereo (1.0f, 180.0f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, pid::DistDrive, 0.25f).mod (M::Velocity, envP (1, EnvP::Decay), 0.02f)
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pid::DistTone, 0.3f).mod (M::Macro1, level (B), 0.35f)
        .macro (1, "RUMBLE").mod (M::Macro2, pid::ReverbDecay, 0.08f).mod (M::Macro2, pid::DistDrive, 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.45f)
        .tags ({ "industrial", "techno", "hip-hop", "sub", "deep", "aggressive", "gritty", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Cold Bass", "A cold, plucky bass with a wide shimmer on top: a hollow pulse over a sine an octave down, a deep, slow chorus above 200 Hz and the low end kept mono, for coldwave, post-punk and moody R&B. Play it in steady eighths or let a note ring; hard notes pluck brighter. M1 tone, M2 pulse width, M3 length, M4 sub; the mod wheel widens the pulse.")
        .wave (A, "Pulse Width", 0.35f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP24, 600.0f, 0.2f, 0.0f, 0.45f)
        .env (1, 0.001f, 0.3f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (2.5f))
        .env (0, 0.001f, 0.6f, 0.4f, 0.15f)
        .mono (0.0f, true)
        .chorus (0.5f, 0.45f, 0.8f, 9.0f, 0.15f)
        .stereo (1.0f, 200.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.2f))
        .mod (M::ModWheel, pos (A), 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "WIDTH").mod (M::Macro2, pos (A), -0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f).mod (M::Macro3, envP (1, EnvP::Decay), 0.08f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.3f)
        .tags ({ "industrial", "r&b", "plucky", "dark", "wide", "analog", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Grinder", "A grinding, inharmonic bass: a saw ring-modulated by a sine at an unrelated ratio, a slow wander in the ratio keeping the grind churning, over a clean sine sub, for industrial, noise rock and the harder end of rap. Play slow, heavy roots; hard notes grind harder. M1 tone, M2 grind, M3 length, M4 sub; the mod wheel speeds the churn.")
        .wave (A, "Saw", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 5, 30.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::RM, XmodSrc::OscB, 0.65f)
        .sub (SubShape::Sine, 0, 0.65f)
        .filter (0, FT::LP24, 950.0f, 0.25f, 0.2f, 0.4f)
        .env (1, 0.001f, 0.4f, 0.2f, 0.15f).mod (M::Env2, cut (0), oct (1.5f))
        .env (0, 0.001f, 1.2f, 0.75f, 0.15f)
        .lfoHz (0, LfoShape::sine(), 0.3f, LfoMode::Free).modBi (M::Lfo1, fine (B), ct (40.0f))
        .mono (0.0f, true)
        .dist (DistType::Tube, 0.4f, 0.6f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.25f)
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.8f))
        .macro (1, "GRIND").mod (M::Macro2, xmodOf (A), 0.3f).mod (M::Macro2, pid::DistDrive, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.3f)
        .tags ({ "industrial", "hip-hop", "metallic", "gritty", "aggressive", "dark", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Drums: four hits from soft to hard on the audition page. Every one has weight under it.
    // =========================================================================================
    b.add ("Drums", "Anvil", "A hammer on an anvil: a hard FM clang with a scrape of bowed metal on the strike, ringing on through a resonator tuned to the key, over a low thump, for industrial and dark rap percussion. The key sets the ring's pitch, so play it on the song's root or fifth; hard hits clang brighter. M1 tone, M2 ring, M3 length, M4 room.")
        .wave (A, "FM 7-2", 0.35f, 0.8f).tune (A, 1).fixedPitch (A).phase (A, 0.0f, 0.0f)
        .sample (B, "Bowed Metal", 0.0f).fixedPitch (B)
        .wave (C, "Sine", 0.0f, 0.0f).tune (C, -2).fixedPitch (C).phase (C, 0.0f, 0.0f).direct (C)
        .env (1, 0.0f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (C), st (14.0f))
        .env (3, 0.0f, 0.3f, 0.0f, 0.1f).mod (M::Env4, level (C), 0.9f)
        .env (2, 0.0f, 0.25f, 0.0f, 0.1f).mod (M::Env3, pos (A), 0.4f).mod (M::Env3, level (B), 0.6f)
        .filter (0, FT::LP24, 3800.0f, 0.1f)
        .env (0, 0.0005f, 1.0f, 0.0f, 1.0f).envShape (0, 0.0f, -0.5f, -0.45f)
        .velocity (0.5f)
        .resonator (ResoChord::Fifth, 1.4f, 0.4f, 0.35f)
        .dist (DistType::Tube, 0.35f, 0.6f)
        .transient (0.5f, 0.0f, 0.5f)
        .stereo (1.0f, 200.0f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.15f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .reverb (0.0f, 1.0f, 0.4f, 0.5f).reverbTone (200.0f, 7000.0f, 25.0f, 0.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f)).mod (M::Macro1, pos (A), 0.2f)
        .macro (1, "RING").mod (M::Macro2, pid::ResoMix, 0.3f).mod (M::Macro2, pid::ResoDecay, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "hip-hop", "metallic", "percussive", "punchy", "sample", "wavetable", "velocity" });

    b.add ("Drums", "Girder Hit", "A struck steel girder: a scrape of metal driven into a low, hollow comb that rings on long after the blow, over a deep thud, clipped hard, for industrial beats and dark cinematic rap. Every key plays the same girder, and its ring outlasts a short note; hard hits are louder and brighter. M1 tone, M2 ring, M3 length, M4 room.")
        .sample (A, "Metal Scrape", 0.7f).fixedPitch (A)
        .noise (NoiseType::Pink, 0.12f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -2).fixedPitch (B).phase (B, 0.0f, 0.0f).direct (B)
        .env (1, 0.0f, 0.08f, 0.0f, 0.05f).mod (M::Env2, pitch (B), st (10.0f))
        .env (2, 0.0f, 0.06f, 0.0f, 0.05f).mod (M::Env3, pid::NoiseLevel, 0.6f)
        .env (3, 0.0f, 0.4f, 0.0f, 0.1f).mod (M::Env4, level (B), 1.0f)
        .filter (0, FT::CombMinus, 220.0f, 0.88f, 0.2f)
        .filter (1, FT::LP24, 4200.0f, 0.05f)
        .env (0, 0.0005f, 1.6f, 0.0f, 1.6f).envShape (0, 0.0f, -0.35f, -0.45f)
        .velocity (0.5f)
        .dist (DistType::HardClip, 0.6f, 1.0f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .reverb (0.0f, 1.2f, 0.5f, 0.6f).reverbTone (180.0f, 6000.0f, 30.0f, 0.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.5f))
        .macro (1, "RING").mod (M::Macro2, reso (0), 0.06f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "hip-hop", "metallic", "percussive", "long", "dark", "sample", "wavetable", "velocity" });

    b.add ("Drums", "Rumble Kick", "A hard kick with a rumble behind it: the Kick sample feeds a short reverb that is driven and darkened into a low roar, the way hard techno makes its rumble, for industrial, hard techno and hard rap. Every key plays the same drum; leave space after each hit for the rumble to breathe. M1 rumble, M2 drive, M3 length, M4 tone; hard hits drive the rumble harder.")
        .sample (A, "Kick", 0.8f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 1.0f).tune (B, -2, -3).fixedPitch (B).phase (B, 0.0f, 0.0f)
        .noise (NoiseType::White, 0.0f, 0.0f)
        .env (1, 0.0f, 0.06f, 0.0f, 0.05f).mod (M::Env2, pitch (B), st (7.0f))
        .env (2, 0.0f, 0.015f, 0.0f, 0.01f).mod (M::Env3, pid::NoiseLevel, 0.5f)
        .env (0, 0.0005f, 0.9f, 0.0f, 0.6f).envShape (0, 0.0f, -0.4f, -0.45f)
        .mono (0.0f, false).velocity (0.5f)
        .reverb (0.28f, 1.1f, 0.5f, 0.7f).reverbTone (30.0f, 5000.0f, 8.0f, 0.1f)
        .dist (DistType::HardClip, 0.45f, 0.6f, 1.0f)
        .fxFilter (FT::LP24, 2200.0f, 0.2f, 0.5f)
        .fxFirst ({ Fx::Reverb, Fx::Distortion, Fx::Filter })
        .transient (0.5f, 0.0f, 0.4f)
        .stereo (1.0f, 160.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .macro (0, "RUMBLE").mod (M::Macro1, pid::ReverbMix, 0.2f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::ReverbDecay, 0.08f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "TONE").mod (M::Macro4, pid::FxfCutoff, oct (1.5f))
        .tags ({ "industrial", "techno", "hip-hop", "punchy", "deep", "aggressive", "sample", "wavetable", "velocity", "mono" });

    b.add ("Drums", "Clatter", "A pile of metal falling: a dense, short burst of scattered grains of scraped metal over a heavy thump, for industrial fills and hard rap transitions. Every key plays the same fall; hard hits are denser and brighter. M1 tone, M2 scatter, M3 length, M4 room.")
        .grain (A, "Metal Scrape", 0.2f, 0.03f, 180.0f, 1.0f).fixedPitch (A)
        .cloud (A, 0.7f, 0.45f, 1.0f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -2).fixedPitch (B).phase (B, 0.0f, 0.0f).direct (B)
        .noise (NoiseType::Brown, 0.3f, 0.0f)
        .env (1, 0.0f, 0.07f, 0.0f, 0.05f).mod (M::Env2, pitch (B), st (12.0f))
        .env (2, 0.0f, 0.15f, 0.0f, 0.05f).mod (M::Env3, pid::NoiseLevel, 0.4f)
        .filter (0, FT::LP24, 4200.0f, 0.1f)
        .env (0, 0.0005f, 1.1f, 0.0f, 0.9f).envShape (0, 0.0f, -0.5f, -0.45f)
        .velocity (0.5f)
        .dist (DistType::HardClip, 0.7f, 1.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f)).mod (M::Velocity, oscParam (A, OscP::GrnDensity), 0.1f)
        .reverb (0.0f, 0.9f, 0.4f, 0.5f).reverbTone (200.0f, 7000.0f, 25.0f, 0.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "SCATTER").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.3f).mod (M::Macro2, oscParam (A, OscP::GrnPitchRand), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "hip-hop", "metallic", "noisy", "percussive", "granular", "wavetable", "velocity" });

    b.add ("Drums", "Piston", "A pneumatic piston: a thick chunk, then a blast of air whose hiss falls away through a sweeping notch, for industrial grooves and hard rap. Every key plays the same stroke; hard hits blast harder. M1 tone, M2 hiss, M3 length, M4 room.")
        .noise (NoiseType::White, 0.9f, 0.0f)
        .wave (A, "Sine", 0.0f, 1.0f).tune (A, -2, 3).fixedPitch (A).phase (A, 0.0f, 0.0f).direct (A)
        .wave (B, "Ring Metal", 0.3f, 0.0f).tune (B, 1).fixedPitch (B).direct (B)
        .env (1, 0.0f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (10.0f)).mod (M::Env2, level (B), 0.5f)
        .env (2, 0.0f, 0.45f, 0.0f, 0.2f).envShape (2, 0.0f, -0.2f, -0.45f)
        .filter (0, FT::Notch, 2500.0f, 0.3f).mod (M::Env3, cut (0), oct (2.0f))
        .filter (1, FT::LP12, 2000.0f, 0.1f).mod (M::Env3, cut (1), oct (2.5f))
        .env (0, 0.0005f, 0.55f, 0.0f, 0.45f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.0f, false).velocity (0.5f)
        .dist (DistType::SoftClip, 0.45f, 0.6f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, pid::NoiseLevel, 0.1f)
        .reverb (0.0f, 0.8f, 0.35f, 0.5f).reverbTone (200.0f, 7000.0f, 20.0f, 0.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "HISS").mod (M::Macro2, envP (2, EnvP::Decay), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "hip-hop", "noisy", "percussive", "punchy", "wavetable", "velocity", "mono" });

    // =========================================================================================
    // Texture: held beds that keep their level; M3 and M4 add time and space from dry
    // =========================================================================================
    b.add ("Texture", "Noise Wall", "A wall of harsh noise that never settles: blue hiss and a low, brown roar torn by a rectifier and crushed flat by a multiband compressor, its grain and colour mutating at random, for noise, power electronics and the harshest industrial. Hold one low note for as long as the wall should stand; the key moves the roar. M1 tone, M2 tear, M3 mutation, M4 space.")
        .noise (NoiseType::Blue, 0.7f, 0.0f, false, 0.7f)
        .sample (A, "Wind", 0.8f).tune (A, -1)
        .sub (SubShape::Triangle, -1, 0.35f)
        .filter (0, FT::LP24, 2800.0f, 0.3f, 0.3f)
        .filter (1, FT::Peak, 1500.0f, 0.6f)
        .lfoHz (0, LfoShape::sine(), 0.8f, LfoMode::Trigger).lfoRandom (0, true)
        .lfoHz (1, LfoShape::sine(), 6.0f, LfoMode::Trigger).lfoRandom (1, false).lfoSmooth (1, 0.3f)
        .modBi (M::Lfo1, cut (0), oct (1.2f))
        .modBi (M::Lfo1, pid::NoiseColor, 0.5f)
        .modBi (M::Lfo2, pid::DistDrive, 0.15f)
        .mod (M::Velocity, level (A), 0.2f)
        .env (0, 0.01f, 1.0f, 1.0f, 0.5f)
        .dist (DistType::Rectify, 0.55f, 0.8f, 0.55f)
        .multiband (0.8f, 0.0f, 0.4f, 2.0f, 0.0f, -3.0f)
        .stereo (1.0f, 250.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.3f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "TEAR").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "MUTATE").mod (M::Macro3, lfoRate (0), rateX2 * 2.0f).mod (M::Macro3, lfoRate (1), rateX2)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "experimental", "noisy", "aggressive", "dirty", "evolving", "sample", "velocity" });

    b.add ("Texture", "Factory Floor", "A machinery bed: the hum of the mains under scraped and struck metal that clanks in eighths, all of it bent out of tune by a frequency shifter, for industrial, dark techno and grimy rap intros. Hold a note for a running factory; it keeps time with the song and the key sets the hum. M1 tone, M2 shift, M3 echo, M4 space; the mod wheel thickens the metal.")
        .sample (A, "Mains Hum", 0.75f).tune (A, -1)
        .grain (B, "Bowed Metal", 0.4f, 0.06f, 40.0f, 0.15f).cloud (B, 0.4f, 0.2f, 0.5f, 0.7f)
        .noise (NoiseType::Digital, 0.06f, 0.0f)
        .sub (SubShape::Sine, -1, 0.3f)
        .filter (0, FT::LP24, 3500.0f, 0.2f)
        .seq (0, { 1.0f, 0.2f, 0.7f, -0.2f, 1.0f, 0.5f, -1.0f, 0.6f }, Eighth, SeqMode::Free)
        .lfo (0, hit (0.5f), Eighth, LfoMode::Free)
        .modUni (M::Lfo1, level (B), 0.65f, M::Seq1)
        .modUni (M::Seq1, pid::NoiseLevel, 0.25f, M::Lfo1)
        .env (0, 0.02f, 1.0f, 1.0f, 0.5f)
        .shifter (ShiftMode::Shift, 23.0f, 0.35f, 0.4f, 0.45f)
        .stereo (1.0f, 200.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.3f)
        .mod (M::ModWheel, oscParam (B, OscP::GrnDensity), 0.3f).mod (M::ModWheel, pid::ShiftFb, 0.2f)
        .delay (EighthD, 0.0f, 0.0f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f, 0.3f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SHIFT").mod (M::Macro2, pid::ShiftFreq, 0.15f).mod (M::Macro2, pid::ShiftFb, 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "techno", "hip-hop", "metallic", "rhythmic", "dark", "sample", "granular", "sequencer", "mod-wheel" });

    b.add ("Texture", "Cooling Tower", "A huge, resonant hum that slowly beats: two sines a third of a hertz apart over a deep sine, ringing through a resonator tuned to the key, with wind passing through it, for industrial, dark ambient and the long intros of dark rap. Hold a low note or two; the beating moves on its own and the wind comes and goes. M1 tone, M2 wind, M3 beat speed, M4 space; the mod wheel lets the resonance ring out.")
        .wave (A, "Sine", 0.0f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, 0, 0, 4.0f).phase (B, 0.0f, 0.0f)
        .sample (C, "Wind", 0.45f)
        .sub (SubShape::Sine, -1, 0.7f)
        .noise (NoiseType::Pink, 0.15f, 0.0f)
        .filter (0, FT::LP24, 1800.0f, 0.15f, 0.2f)
        .lfoHz (0, LfoShape::sine(), 0.07f, LfoMode::Free).modUni (M::Lfo1, level (C), 0.3f)
        .env (0, 0.02f, 1.0f, 1.0f, 0.5f)
        .resonator (ResoChord::Octave, 2.0f, 0.5f, 0.45f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .stereo (1.0f, 200.0f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.3f)
        .mod (M::ModWheel, pid::ResoDecay, 0.15f)
        .reverb (0.0f, 1.5f, 0.6f, 0.5f).reverbTone (200.0f, 5000.0f, 40.0f, 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pid::ResoBright, 0.4f)
        .macro (1, "WIND").mod (M::Macro2, level (C), 0.3f).mod (M::Macro2, pid::NoiseLevel, 0.15f)
        .macro (2, "BEAT").mod (M::Macro3, fine (B), ct (8.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "ambient", "hip-hop", "deep", "dark", "evolving", "sample", "wavetable", "mod-wheel" });

    b.add ("Texture", "Wire Feedback", "A controlled feedback squeal: a tone feeding back on itself through a resonator, a whistle that wavers and swells over a low, steady drone, for industrial, noise and tense rap interludes. Hold a note and ride the wheel: at rest it whines, pushed up it howls. M1 tone, M2 squeal, M3 swell speed, M4 space; the mod wheel brings the howl.")
        .wave (A, "Sine", 0.0f, 0.55f).phase (A, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscA, 0.35f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 2, 0, 0.0f).phase (B, 0.0f, 0.0f)
        .wave (C, "Triangle", 0.0f, 0.5f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.35f)
        .filter (0, FT::LP24, 3200.0f, 0.2f)
        .lfoHz (0, LfoShape::sine(), 0.35f, LfoMode::Free).lfoRandom (0, true)
        .modBi (M::Lfo1, level (B), 0.15f).modBi (M::Lfo1, xmodOf (A), 0.15f).modBi (M::Lfo1, fine (B), ct (12.0f))
        .env (0, 0.03f, 1.0f, 1.0f, 0.5f)
        .resonator (ResoChord::Octave, 2.5f, 0.55f, 0.35f)
        .dist (DistType::SoftClip, 0.3f, 0.5f)
        .stereo (1.0f, 200.0f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.3f)
        .mod (M::ModWheel, xmodOf (A), 0.35f).mod (M::ModWheel, pid::ResoMix, 0.3f).mod (M::ModWheel, level (B), 0.2f)
        .reverb (0.0f, 1.4f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f, 0.3f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, pid::ResoBright, 0.4f).mod (M::Macro1, level (B), 0.04f)
        .macro (1, "SQUEAL").mod (M::Macro2, xmodOf (A), 0.25f).mod (M::Macro2, pid::ResoBright, 0.2f)
        .macro (2, "SWELL").mod (M::Macro3, lfoRate (0), rateX2 * 2.0f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "experimental", "eerie", "metallic", "evolving", "fm", "wavetable", "mod-wheel" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "Frost Line", "A cold, chorused lead: two pulses a few cents apart over a triangle an octave down, through a slow chorus and warm tape, the sound of coldwave and post-punk lines. Play single lines in the middle of the keyboard; overlapping notes glide a little and hard notes open it. M1 tone, M2 pulse width, M3 echo, M4 space; the mod wheel adds vibrato.")
        .wave (A, "Pulse Width", 0.3f, 0.75f).phase (A, 0.0f, 0.2f)
        .wave (B, "Pulse Width", 0.4f, 0.55f).tune (B, 0, 0, 8.0f).phase (B, 0.5f, 0.2f)
        .wave (C, "Triangle", 0.0f, 0.6f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP24, 2600.0f, 0.2f, 0.1f, 0.4f)
        .env (1, 0.002f, 0.4f, 0.3f, 0.3f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.003f, 0.8f, 0.85f, 0.3f)
        .mono (0.05f, true, true)
        .chorus (0.45f, 0.35f, 0.6f, 10.0f, 0.15f)
        .stereo (1.0f, 200.0f)
        .tape (0.15f, 0.1f, 0.3f, 0.0f, 0.3f)
        .delay (EighthD, 0.0f, 0.0f)
        .reverb (0.0f, 1.4f, 0.5f, 0.5f).reverbTone (200.0f, 7000.0f, 30.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .wheelVibrato (18.0f, 5.2f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WIDTH").mod (M::Macro2, pos (A), 0.3f).mod (M::Macro2, pos (B), -0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "industrial", "synthwave", "dark", "detuned", "analog", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Sneer Lead", "A snarling, distorted lead: a square and a saw through a resonant ladder high-pass that bites off the bottom, driven hard, with a clean square underneath to keep it full, for synth-punk, industrial and hard rap hooks. Play short, spat-out lines; hard notes snarl more and aftertouch pushes the bite. M1 bite, M2 drive, M3 echo, M4 space; the mod wheel adds vibrato.")
        .wave (A, "Square", 0.0f, 0.8f).phase (A, 0.0f, 0.2f)
        .wave (B, "Saw", 0.0f, 0.45f).tune (B, 0, 0, -7.0f).phase (B, 0.0f, 0.2f)
        .sub (SubShape::Square, -1, 0.35f, true)
        .filter (0, FT::LadderHP24, 380.0f, 0.55f, 0.3f, 0.5f)
        .env (1, 0.001f, 0.2f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.002f, 0.5f, 0.85f, 0.25f)
        .mono (0.0f, true)
        .dist (DistType::HardClip, 0.45f, 0.7f, 0.5f)
        .fxFilter (FT::LP24, 4200.0f, 0.1f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.25f)
        .delay (Eighth, 0.0f, 0.0f)
        .reverb (0.0f, 1.2f, 0.4f, 0.5f).reverbTone (200.0f, 7000.0f, 25.0f, 0.3f)
        .mod (M::Velocity, reso (0), 0.2f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .wheelVibrato (20.0f, 5.8f)
        .drift (2)
        .macro (0, "BITE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.35f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "industrial", "electro", "aggressive", "gritty", "dirty", "wavetable", "velocity", "aftertouch", "mod-wheel", "mono" });

    b.add ("Lead", "Mourning Line", "A dark, mournful lead: two saws a little apart under a closed filter, swept by a slow flanger, over a sine an octave down, for darkwave, gothic lines and moody R&B. Play slow lines low on the keyboard; overlapping notes glide and hard notes open it, and on an MPE controller pressing into a note opens it and sliding up the key deepens the flange. M1 tone, M2 flange, M3 echo, M4 space; the mod wheel adds vibrato and aftertouch opens it.")
        .wave (A, "Saw", 0.0f, 0.7f).phase (A, 0.0f, 0.2f)
        .wave (B, "Saw", 0.0f, 0.6f).tune (B, 0, 0, 12.0f).phase (B, 0.5f, 0.2f)
        .wave (C, "Sine", 0.0f, 0.55f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP24, 1500.0f, 0.25f, 0.15f, 0.4f)
        .env (1, 0.005f, 0.6f, 0.4f, 0.3f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.005f, 1.0f, 0.9f, 0.35f)
        .mono (0.08f, true, true)
        .flanger (0.4f, 0.12f, 0.7f, 0.55f, 0.6f)
        .stereo (1.0f, 200.0f)
        .tape (0.1f, 0.05f, 0.3f, 0.0f, 0.3f)
        .delay (QuarterD, 0.0f, 0.0f)
        .reverb (0.0f, 1.6f, 0.6f, 0.5f).reverbTone (200.0f, 6000.0f, 35.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .set (pid::MpeOn, 1.0f).mod (M::Slide, pid::FlangerFb, 0.25f)
        .wheelVibrato (16.0f, 5.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FLANGE").mod (M::Macro2, pid::FlangerFb, 0.3f).mod (M::Macro2, pid::FlangerDepth, 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "industrial", "r&b", "dark", "detuned", "analog", "wavetable", "velocity", "mod-wheel", "aftertouch", "mpe", "mono", "glide" });

    b.add ("Lead", "Clang Lead", "A clanging, metallic lead: a bright saw and a square shifted 13 Hz out of tune with themselves, so every harmonic rings against its neighbour like struck steel, over a clean sine an octave down, for industrial hooks and dark rap. Play short phrases; hard notes clang brighter. M1 tone, M2 clang, M3 echo, M4 space; the mod wheel adds vibrato.")
        .wave (A, "Saw", 0.0f, 0.65f).phase (A, 0.0f, 0.2f)
        .wave (B, "Square", 0.0f, 0.45f).tune (B, 1).phase (B, 0.0f, 0.2f)
        .wave (C, "Sine", 0.0f, 0.6f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP24, 3000.0f, 0.2f, 0.1f, 0.4f)
        .env (1, 0.002f, 0.3f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.002f, 0.7f, 0.8f, 0.3f)
        .mono (0.0f, true)
        .shifter (ShiftMode::Shift, 13.0f, 0.2f, 0.15f, 0.5f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .stereo (1.0f, 250.0f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.25f)
        .delay (Eighth, 0.0f, 0.0f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 7000.0f, 25.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .wheelVibrato (18.0f, 5.5f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "CLANG").mod (M::Macro2, pid::ShiftMix, 0.3f).mod (M::Macro2, pid::ShiftFb, 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "industrial", "hip-hop", "metallic", "bright", "aggressive", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Pad
    // =========================================================================================
    b.add ("Pad", "Rust Pad", "A cold, dark pad with a metallic sheen: detuned saws under a low filter, a resonant comb ringing on top and slowly drifting, over a sine an octave down, for darkwave, industrial and cold R&B. Play wide chords low in the middle; hard chords bring the sheen forward. M1 tone, M2 sheen, M3 length, M4 space; the mod wheel moves the comb.")
        .wave (A, "Saw", 0.0f, 0.7f).unison (A, 3, 0.18f, 0.7f, 0.8f).phase (A, 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP24, 1100.0f, 0.2f, 0.1f, 0.4f)
        .filter (1, FT::CombPlus, 700.0f, 0.6f, 0.0f, 0.6f).f (1, FltP::Mix, 0.35f)
        .lfoHz (0, LfoShape::sine(), 0.09f, LfoMode::Trigger).lfoPhase (0, 0.25f).modBi (M::Lfo1, cut (1), oct (0.6f))
        .env (0, 0.01f, 1.0f, 1.0f, 0.45f)
        .chorus (0.3f, 0.25f, 0.5f, 12.0f, 0.1f)
        .stereo (1.0f, 200.0f)
        .tape (0.05f, 0.0f, 0.3f, 0.0f, 0.3f)
        .reverb (0.0f, 1.6f, 0.6f, 0.5f).reverbTone (200.0f, 6000.0f, 40.0f, 0.3f)
        .mod (M::Velocity, filterParam (1, FltP::Mix), 0.2f)
        .mod (M::ModWheel, cut (1), oct (1.0f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SHEEN").mod (M::Macro2, reso (1), 0.25f).mod (M::Macro2, filterParam (1, FltP::Mix), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "r&b", "dark", "metallic", "wide", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Bunker", "A low, oppressive pad: a saw drone and brown noise under a closed filter, a notch slowly sweeping through it, over a deep sine, like air moving in a concrete bunker, for industrial, dark ambient and dark rap. Hold low chords or single notes; hard notes open it a little. M1 tone, M2 sweep depth, M3 length, M4 space; the mod wheel speeds the sweep.")
        .wave (A, "Saw", 0.0f, 0.7f).tune (A, -1).phase (A, 0.0f, 1.0f)
        .wave (B, "Saw", 0.0f, 0.5f).tune (B, -1, 0, 9.0f).phase (B, 0.0f, 1.0f)
        .noise (NoiseType::Brown, 0.55f, 0.0f)
        .sub (SubShape::Sine, -1, 0.5f)
        .filter (0, FT::LP24, 1200.0f, 0.2f, 0.2f, 0.3f)
        .filter (1, FT::Notch, 500.0f, 0.1f)
        .lfoHz (0, LfoShape::triangle(), 0.08f, LfoMode::Trigger).lfoPhase (0, 0.25f).modBi (M::Lfo1, cut (1), oct (2.0f))
        .env (0, 0.01f, 1.0f, 1.0f, 0.45f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .stereo (1.0f, 200.0f)
        .chorus (0.2f, 0.2f, 0.4f, 14.0f, 0.1f)
        .tape (0.05f, 0.0f, 0.3f, 0.0f, 0.35f)
        .reverb (0.0f, 1.6f, 0.6f, 0.5f).reverbTone (200.0f, 5000.0f, 40.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SWEEP").mod (M::Macro2, reso (1), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "ambient", "hip-hop", "dark", "deep", "noisy", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Dead Channel", "A pad that is mostly static: digital noise through a formant filter that slowly mouths vowels, over a dark, minor drone of a root, an octave below and a quiet minor third, like a dead television channel tuned to a chord, for industrial, dark ambient and eerie rap beats. Hold single notes and let the static talk; hard notes bring the drone forward. M1 tone, M2 static, M3 length, M4 space; the mod wheel moves the vowels faster.")
        .noise (NoiseType::Digital, 0.75f, 0.0f, false, 0.6f)
        .wave (A, "Triangle", 0.0f, 0.55f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .wave (C, "Sine", 0.0f, 0.18f).tune (C, 1, 3).phase (C, 0.0f, 0.0f)
        .filter (0, FT::Formant, 900.0f, 0.5f, 0.1f)
        .lfoHz (0, LfoShape::triangle(), 0.12f, LfoMode::Trigger).lfoPhase (0, 0.25f).modBi (M::Lfo1, morphOf (0), 0.4f)
        .env (0, 0.01f, 1.0f, 1.0f, 0.45f)
        .stereo (1.0f, 250.0f)
        .tape (0.05f, 0.0f, 0.3f, 0.0f, 0.35f)
        .reverb (0.0f, 1.5f, 0.6f, 0.5f).reverbTone (200.0f, 6000.0f, 40.0f, 0.3f)
        .mod (M::Velocity, level (A), 0.2f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "STATIC").mod (M::Macro2, pid::NoiseLevel, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "ambient", "hip-hop", "noisy", "eerie", "digital", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Sequence: hold a key; rhythm, roots and octaves only
    // =========================================================================================
    b.add ("Sequence", "Assembly Line", "A relentless loop of clanking metal: struck metal hits in sixteenths, each step at a level of its own and some thrown an octave or a fifth off, over a low thump on the beat, for hard techno, industrial and hard rap. Hold one key and it runs in time with the song; the key sets the clank. M1 tone, M2 metal, M3 echo, M4 space; hard notes hit harder.")
        .wave (A, "Ring Metal", 0.4f, 0.0f).phase (A, 0.0f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -2).fixedPitch (B).phase (B, 0.0f, 0.0f).direct (B)
        .noise (NoiseType::Blue, 0.0f, 0.0f)
        .filter (0, FT::BP12, 1800.0f, 0.3f, 0.2f, 0.5f)
        .seq (0, { 1.0f, 0.1f, 0.6f, 0.2f, 0.9f, -0.2f, 0.6f, 0.4f }, Sixteenth, SeqMode::Trigger)
        .seq (1, { 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.2917f, 0.0f, -0.5f, 0.0f, 0.5f, 0.0f, 0.0f }, Sixteenth, SeqMode::Trigger)
        .lfo (0, hit (0.4f), Sixteenth, LfoMode::Trigger)
        .lfo (1, hit (0.8f), Quarter, LfoMode::Trigger)
        .modUni (M::Lfo1, level (A), 0.85f, M::Seq1)
        .modUni (M::Lfo1, pid::NoiseLevel, 0.2f, M::Seq1)
        .modUni (M::Lfo2, level (B), 0.8f)
        .modUni (M::Lfo2, pitch (B), st (10.0f))
        .modBi (M::Seq2, pitch (A), st (24.0f))
        .env (0, 0.001f, 1.0f, 1.0f, 0.15f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.6f, 0.8f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .delay (SixteenthD, 0.0f, 0.0f)
        .reverb (0.0f, 1.0f, 0.4f, 0.5f).reverbTone (200.0f, 6000.0f, 25.0f, 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "METAL").mod (M::Macro2, pos (A), 0.35f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "techno", "industrial", "metallic", "rhythmic", "aggressive", "sequencer", "wavetable", "velocity", "mono" });

    b.add ("Sequence", "Rivet Gun", "A rivet gun firing in bursts: metallic ratchets in thirty-second notes, a burst and a rest, over a heavy chug on every burst, for industrial, hard techno and drill-hard rap. Hold one key and it fires in time with the song; the key sets the ring of the metal. M1 tone, M2 metal, M3 echo, M4 space; hard notes fire harder.")
        .wave (A, "Metal Cluster", 0.3f, 0.0f).tune (A, 1).phase (A, 0.0f, 0.5f)
        .noise (NoiseType::White, 0.0f, 0.0f)
        .wave (B, "Square", 0.0f, 0.0f).tune (B, -2).fixedPitch (B).phase (B, 0.0f, 0.0f).toFilter2 (B)
        .filter (0, FT::BP12, 2200.0f, 0.35f, 0.2f, 0.5f)
        .filter (1, FT::LP24, 380.0f, 0.2f, 0.2f, 0.5f)
        .parallel()
        .seq (0, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f }, ThirtySecond, SeqMode::Trigger)
        .lfo (0, hit (0.7f), ThirtySecond, LfoMode::Trigger)
        .modUni (M::Lfo1, level (A), 0.85f, M::Seq1)
        .modUni (M::Lfo1, pid::NoiseLevel, 0.35f, M::Seq1)
        .modUni (M::Seq1, level (B), 0.7f)
        .env (0, 0.001f, 1.0f, 1.0f, 0.15f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.35f, 0.6f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .delay (SixteenthD, 0.0f, 0.0f)
        .reverb (0.0f, 1.0f, 0.4f, 0.5f).reverbTone (200.0f, 6000.0f, 25.0f, 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "METAL").mod (M::Macro2, pos (A), 0.35f).mod (M::Macro2, reso (0), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "techno", "drill", "metallic", "rhythmic", "aggressive", "sequencer", "wavetable", "velocity", "mono" });

    b.add ("Sequence", "Tom March", "A drum machine's toms marching in eighths, the low tom on the beat and the floor and middle toms answering, each with a deep thump under it, for post-punk, minimal synth and dark, marching rap. Hold one key and the toms march in time with the song; every key plays the same toms, and hard notes hit harder. M1 tone, M2 drive, M3 length, M4 space.")
        .sample (A, "Tom Low", 1.0f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, -1, -5).fixedPitch (B).phase (B, 0.0f, 0.0f)
        .seq (0, { 0.0f, 0.0f, 0.4167f, 0.0f, -0.4167f, 0.0f, 0.4167f, 0.0f }, Eighth, SeqMode::Free)
        .modBi (M::Seq1, pitch (A), st (12.0f)).modBi (M::Seq1, pitch (B), st (12.0f))
        .env (1, 0.0f, 0.06f, 0.0f, 0.05f).mod (M::Env2, pitch (B), st (10.0f))
        .env (0, 0.0005f, 0.45f, 0.0f, 0.25f).envShape (0, 0.0f, -0.35f, -0.45f)
        .arp (ArpMode::Up, Eighth, 0.8f, 1)
        .mono (0.0f, false).velocity (0.5f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .filter (0, FT::LP12, 2200.0f, 0.1f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .reverb (0.0f, 1.0f, 0.4f, 0.5f).reverbTone (200.0f, 6000.0f, 25.0f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "hip-hop", "percussive", "rhythmic", "analog", "sequencer", "arp", "sample", "velocity" });

    // =========================================================================================
    // FX
    // =========================================================================================
    b.add ("FX", "Power Surge", "An electrical surge: the hum of the mains, buzzing under amplitude modulation that races upward, tears through a rectifier as it rises and cuts out dead at the top, for industrial transitions and hard rap drops. Play one note and hold it through the rise; let go early for a shorter surge. M1 tone, M2 tear, M3 rise time, M4 space.")
        .sample (A, "Mains Hum", 0.9f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::AM, XmodSrc::OscB, 0.8f)
        .wave (C, "Saw", 0.0f, 0.45f).phase (C, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.5f)
        .env (1, 2.8f, 0.0f, 1.0f, 0.05f).envShape (1, 0.4f, 0.0f, 0.0f)
        .mod (M::Env2, pitch (B), st (36.0f)).mod (M::Env2, pitch (C), st (24.0f)).mod (M::Env2, pid::DistDrive, 0.4f)
        .filter (0, FT::LP24, 1200.0f, 0.3f)
        .mod (M::Env2, cut (0), oct (3.0f))
        .env (0, 0.02f, 0.05f, 0.0f, 0.05f).e (0, EnvP::Hold, 3.0f)
        .mono (0.0f, false)
        .dist (DistType::Rectify, 0.35f, 0.7f, 0.6f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "TEAR").mod (M::Macro2, pid::DistMix, 0.2f).mod (M::Macro2, xmodOf (A), 0.15f)
        .macro (2, "RISE").mod (M::Macro3, envP (1, EnvP::Attack), 0.1f).mod (M::Macro3, envP (0, EnvP::Hold), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "industrial", "hip-hop", "noisy", "aggressive", "digital", "sample", "wavetable" });

    b.add ("FX", "Metal Slam", "A steel bunker door slamming: a heavy impact ringing through a resonator into a long, dark room that answers a moment late, over a deep boom, for industrial, dark cinematic rap and horror. Play one low note; the key tunes the door's ring. M1 tone, M2 ring, M3 length, M4 space.")
        .sample (A, "Impact", 1.0f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -1).phase (B, 0.0f, 0.0f).direct (B)
        .env (1, 0.0f, 0.15f, 0.0f, 0.1f).mod (M::Env2, pitch (B), st (12.0f))
        .env (3, 0.0f, 0.7f, 0.0f, 0.2f).mod (M::Env4, level (B), 0.8f)
        .filter (0, FT::LP24, 4000.0f, 0.15f)
        .env (0, 0.0005f, 2.5f, 0.0f, 1.0f).envShape (0, 0.0f, -0.45f, -0.45f)
        .mono (0.0f, false)
        .resonator (ResoChord::Fifth, 1.8f, 0.4f, 0.35f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .reverb (0.3f, 3.2f, 0.85f, 0.75f).reverbTone (150.0f, 3000.0f, 50.0f, 0.2f)
        .stereo (1.0f, 150.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "RING").mod (M::Macro2, pid::ResoMix, 0.3f).mod (M::Macro2, pid::ResoDecay, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::ReverbDecay, 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "industrial", "cinematic", "hip-hop", "metallic", "dark", "long", "sample", "wavetable" });
}

} // namespace cnoidal::bank
