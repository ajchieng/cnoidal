// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Core II": the pilot of the second thousand sounds, one or more of every category
// but Keys, Strings and Brass (its synth imitations of real instruments were dropped or renamed
// after listening, and on 2026-12-31 the last two were renamed and refiled).
// It is written to the rules of docs/preset-style-guide.md, and it plays the parts of the engine
// the first bank left unheard: the Cnoidal and Chip tables and the new instrument tables, the
// drum, cinematic and voice samples, every warp mode, the filter types and the routings no sound
// used, aftertouch, MPE, and the arpeggiator's Down / Up.
//
// The brief, one line per sound:
//   Bass       Cnoidal Sub (a sub that grows cnoidal crests when played hard), Soliton Bass
//              (a soliton train through a resonant ladder, squelching and sliding), Rectified
//              Growl (dubstep: a talking table, a morphing filter, rectified fuzz), Tube Thump
//              (house: a round tube bass with a bent knock and a peak filter), Pulse Pusher
//              (techno: a square bent lopsided by an envelope), Mirror Reese (drum and bass:
//              mirrored saws, sine folded)
//   Lead       8-Bit Hero (a console pulse lead), Pressure Lead (MPE: slide, pressure and bend
//              per finger), Woody Lead (clarinet and double-reed tables, vibrato under the fingers),
//              Soliton Lead (a leaning cnoidal wave, softly synced), Overtone Lead (a throat
//              singer whose overtone the mod wheel steers), Lone Lament (a slow, low solo line)
//   Pad        Cnoidal Tide (two cnoidal tables in parallel filters), Prime Air (prime and
//              Fibonacci partials), Bloom Pad (odd and even blooms between two filters), Phaser
//              Dawn (saws through the phaser filter), Breathing Glass (MPE: glass that swells
//              under each finger), Silk Drift (a sampled pad and pulse waves, thinned by a
//              high-pass ladder)
//   Pluck      Pixel Pluck (a 4-bit pluck), Hollow Pluck (noise in a negative comb: a plucked
//              tube), Rubber Pluck (FM with a bend in the attack), Barking Bend (a struck synth
//              tone that bends when played hard)
//   Bells      Tropic Ping, Wood Mallets (sampled bars over a mallet table), Cluster Chime (metal
//              clusters, amplitude-modulated)
//   Arp        Fall and Rise (Down / Up), Cartridge Run (an 8-bit run in thirty-seconds),
//              Collision Arp (soliton collisions that follow the keys)
//   Sequence   Choir Gate (a choir chopped by S1), Quantize Walk (S1 steps the quantize warp),
//              Euclid Bass (five hits in eight against a filter line of seven)
//   Texture    Cricket Field (insects in grains over wind), Hearth (fire and gusts)
//   FX         Underwater (rising bubbles), Glitch Burst (scrambled digital waves)
//   Drums      Crack Snare, Shaker Hat (each made of the drum samples)
//   Vocal      Hum Open (a hum the mod wheel opens to "ah"), Breath Choir (a choir with breath
//              and whispers)
//   Chords     Deep Stab (dub techno), Neon Chords (synthwave pulse chords), Supersaw Stab,
//              Sync Swell (octave saws with a synced bite and a swelling filter), Chapel Air
//              (pipe organ tables with a breath at the start and an octave layer)
//   Cinematic  Braam Wall (braam, bass choir and an impact), Dread Bed (a tension bed with
//              metal in grains)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addCoreII (Bank& b)
{
    b.pack ("Core II");

    // =========================================================================================
    // Bass
    // =========================================================================================
    b.add ("Bass", "Cnoidal Sub", "A round, deep sub that grows the sharp crests of a cnoidal wave the harder you play. The mod wheel and M1 push it toward a train of crests, M2 adds drive, M3 shortens the note.")
        .wave (A, "Cnoidal", 0.08f).phase (A, 0.0f, 0.0f)
        .mod (M::Velocity, pos (A), 0.35f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP12, 1800.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.003f, 0.6f, 0.9f, 0.12f)
        .mono (0.04f)
        .dist (DistType::Tube, 0.15f, 0.5f)
        .macro (0, "CREST").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.5f)
        .macro (2, "SHORT").mod (M::Macro3, envP (0, EnvP::Sustain), -0.8f)
        .tags ({ "sub", "deep", "dry", "hip-hop", "cnoidal", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Soliton Bass", "A squelchy, dirty, sliding bass from a train of solitons through a resonant ladder filter that sweeps down through each note, legato notes sliding into each other. Play hard for a wider sweep; the mod wheel adds resonance. M1 cutoff, M2 resonance, M3 sweep length, M4 the train's spacing.")
        .wave (A, "Soliton Train", 0.15f, 1.0f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.5f).phase (B, 0.0f, 0.0f)                        // a clean fundamental under the train
        .filter (0, FT::LadderLP12, 260.0f, 0.62f, 0.25f, 0.35f).gain (0, 4.0f)
        .env (1, 0.001f, 0.55f, 0.15f, 0.2f).mod (M::Env2, cut (0), oct (3.5f)).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, cut (0), oct (1.5f))
        .mod (M::ModWheel, reso (0), 0.25f)
        .env (0, 0.002f, 0.6f, 0.8f, 0.12f)
        .mono (0.07f)
        .dist (DistType::Tube, 0.2f, 0.4f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "SWEEP").mod (M::Macro3, envP (1, EnvP::Decay), 0.25f)
        .macro (3, "SPACING").mod (M::Macro4, pos (A), 0.4f)
        .tags ({ "electro", "dirty", "dry", "techno", "cnoidal", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Rectified Growl", "A talking, growling dubstep bass over a clean sub: a morphing filter wobbles in eighths and a rectifier adds octave fuzz. Aftertouch and the mod wheel make it talk more. M1 growl, M2 fuzz, M3 wobble rate.")
        .wave (A, "Talking Bass", 0.2f).unison (A, 2, 0.1f, 0.7f, 0.4f)
        .sub (SubShape::Sine, 0, 0.7f, true)
        .filter (0, FT::Morph24, 900.0f, 0.35f, 0.3f).morph (0, 0.2f)
        .lfo (0, LfoShape::triangle(), Eighth, LfoMode::Trigger)
        .modUni (M::Lfo1, morphOf (0), 0.5f).modUni (M::Lfo1, cut (0), oct (2.0f))
        .mod (M::ModWheel, pos (A), 0.5f)
        .mod (M::Aftertouch, pos (A), 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.003f, 0.5f, 1.0f, 0.1f)
        .mono (0.03f)
        .dist (DistType::Rectify, 0.4f, 0.5f)
        .comp (-16.0f, 4.0f, 3.0f)
        .macro (0, "GROWL").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "FUZZ").mod (M::Macro2, pid::DistMix, 0.4f).mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "RATE").mod (M::Macro3, lfoRate (0), rateX2)
        .tags ({ "dubstep", "aggressive", "gritty", "dry", "wavetable", "unison", "aftertouch", "mod-wheel", "velocity", "mono" });

    b.add ("Bass", "Tube Thump", "A warm, round, thumping bass for deep house and garage, with a soft knock at the front and a peak filter for body. Play hard for more knock; the mod wheel opens it. M1 knock length, M2 body, M3 warmth.")
        .wave (A, "Tube Bass", 0.3f).phase (A, 0.0f, 0.0f)
        .warp (A, WarpMode::BendMinus, 0.0f)
        .env (1, 0.001f, 0.18f, 0.0f, 0.1f).mod (M::Env2, warpOf (A), 0.5f)
        .mod (M::Velocity, warpOf (A), 0.3f)
        .sub (SubShape::Triangle, 0, 0.35f)
        .filter (0, FT::LP24, 1400.0f, 0.1f, 0.1f, 0.3f)
        .filter (1, FT::Peak, 180.0f, 0.4f)
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .env (0, 0.002f, 0.45f, 0.6f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.25f, 0.6f)
        .macro (0, "KNOCK").mod (M::Macro1, envP (1, EnvP::Decay), 0.2f)
        .macro (1, "BODY").mod (M::Macro2, reso (1), 0.4f)
        .macro (2, "WARMTH").mod (M::Macro3, pid::DistDrive, 0.5f).mod (M::Macro3, cut (0), -oct (1.0f))
        .tags ({ "house", "warm", "deep", "punchy", "dry", "warp", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Pulse Pusher", "A punchy, nasal techno bass from a lopsided square wave: every note starts nasal and settles hollow. Play hard for more bend; the mod wheel opens the filter. M1 lopsided, M2 cutoff, M3 decay.")
        .wave (A, "Square").phase (A, 0.0f, 0.0f)
        .warp (A, WarpMode::Asym, 0.2f)
        .env (1, 0.001f, 0.25f, 0.0f, 0.15f).mod (M::Env2, warpOf (A), 0.5f)
        .mod (M::Velocity, warpOf (A), 0.25f)
        .sub (SubShape::Sine, 0, 0.5f)
        .filter (0, FT::LP24, 700.0f, 0.25f, 0.2f, 0.4f)
        .mod (M::ModWheel, cut (0), oct (2.5f))
        .env (0, 0.002f, 0.3f, 0.4f, 0.08f)
        .mono (0.02f)
        .dist (DistType::HardClip, 0.2f, 0.5f)
        .macro (0, "LOPSIDED").mod (M::Macro1, warpOf (A), 0.5f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (3.0f))
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .tags ({ "techno", "electro", "punchy", "hollow", "dry", "warp", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Mirror Reese", "A dark, beating drum and bass reese of two mirrored saws folded by a sine shaper. The stereo is in the upper saw, so the low end stays mono. The mod wheel speeds up the beating. M1 mirror, M2 fold, M3 cutoff.")
        .wave (A, "Dual Saw", 0.4f).phase (A, 0.0f, 0.0f).warp (A, WarpMode::Mirror, 0.3f)
        .wave (B, "Dual Saw", 0.4f, 0.6f).tune (B, 1, 0, 9.0f).unison (B, 3, 0.25f, 0.7f, 0.6f).warp (B, WarpMode::Mirror, 0.3f)
        .sub (SubShape::Sine, 0, 0.6f, true)
        .filter (0, FT::LP24, 900.0f, 0.2f, 0.3f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.2f, LfoMode::Free).mod (M::Lfo1, warpOf (A), 0.15f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 3.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.004f, 0.6f, 1.0f, 0.15f)
        .mono (0.05f)
        .dist (DistType::SineFold, 0.2f, 0.4f)
        .macro (0, "MIRROR").mod (M::Macro1, warpOf (A), 0.5f).mod (M::Macro1, warpOf (B), 0.5f)
        .macro (1, "FOLD").mod (M::Macro2, pid::DistDrive, 0.5f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (3.0f))
        .tags ({ "dnb", "dark", "detuned", "gritty", "dry", "warp", "unison", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "8-Bit Hero", "A bright, retro chiptune pulse lead: the mod wheel narrows the pulse, a quick vibrato fades in on held notes, and hard notes blip an octave up. M1 width, M2 crunch, M3 echo.")
        .wave (A, "Chip Pulse").phase (A, 0.0f, 0.0f)
        .mod (M::ModWheel, pos (A), 1.0f)
        .env (1, 0.0f, 0.06f, 0.0f, 0.05f).modUni (M::Env2, pitch (A), st (12.0f), M::Velocity)
        .autoVibrato (25.0f, 7.0f, 0.3f, 0.3f)
        .env (0, 0.001f, 0.3f, 0.85f, 0.08f)
        .mono (0.0f)
        .dist (DistType::Downsample, 0.3f, 0.5f)
        .delay (EighthD, 0.3f, 0.18f)
        .macro (0, "WIDTH").mod (M::Macro1, pos (A), 0.6f)
        .macro (1, "CRUNCH").mod (M::Macro2, pid::DistDrive, 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.35f)
        .tags ({ "chiptune", "bright", "digital", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Pressure Lead", "A warm MPE saw lead: each finger bends its own pitch, sliding up the key opens the filter, and pressing harder bends the wave and adds vibrato. On an ordinary keyboard, aftertouch presses and the mod wheel opens it. M1 bend, M2 drive, M3 echo.")
        .wave (A, "Saw").unison (A, 3, 0.12f, 0.6f, 0.5f)
        .warp (A, WarpMode::BendPlus, 0.1f)
        .wave (B, "Analog Square", 0.4f, 0.45f).tune (B, -1)
        .set (pid::MpeOn, 1.0f)
        .filter (0, FT::LP24, 1200.0f, 0.25f, 0.2f, 0.5f)
        .mod (M::Slide, cut (0), oct (3.0f))
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, warpOf (A), 0.4f)
        .lfoHz (0, LfoShape::sine(), 5.5f, LfoMode::Trigger)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Aftertouch).mod (M::Lfo1, fine (B), ct (20.0f), M::Aftertouch)
        .env (0, 0.005f, 0.5f, 0.9f, 0.25f)
        .dist (DistType::Tube, 0.25f, 0.6f)
        .delay (Quarter, 0.3f, 0.15f)
        .macro (0, "BEND").mod (M::Macro1, warpOf (A), 0.5f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.35f)
        .tags ({ "warm", "mpe", "aftertouch", "mod-wheel", "velocity", "warp", "unison", "wavetable" });

    b.add ("Lead", "Woody Lead", "A woody, hollow, breathy lead with a natural warmth, for film score themes and gentle, earthy melodies. Aftertouch and the mod wheel both add vibrato; play hard for a brighter, buzzier tone. M1 buzz, M2 breath, M3 room.")
        .wave (A, "Clarinet", 0.3f).phase (A, 0.0f, 0.0f)
        .wave (B, "Double Reed", 0.3f, 0.4f).tune (B, 0, 0, 4.0f)
        .noise (NoiseType::Pink, 0.08f, 0.3f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, pos (A), 0.4f).mod (M::Velocity, cut (0), oct (1.0f))
        .wheelVibrato (25.0f, 5.2f)
        .lfoHz (0, LfoShape::sine(), 5.2f, LfoMode::Trigger)
        .mod (M::Lfo1, fine (A), ct (25.0f), M::Aftertouch).mod (M::Lfo1, fine (B), ct (25.0f), M::Aftertouch)
        .env (0, 0.04f, 0.3f, 0.9f, 0.15f)
        .mono (0.06f)
        .reverb (0.2f, 1.8f, 0.5f)
        .macro (0, "BUZZ").mod (M::Macro1, pos (A), 0.5f).mod (M::Macro1, pos (B), 0.4f)
        .macro (1, "BREATH").mod (M::Macro2, pid::NoiseLevel, 0.3f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.35f)
        .tags ({ "organic", "warm", "hollow", "cinematic", "wavetable", "aftertouch", "mod-wheel", "velocity", "glide", "mono" });

    b.add ("Lead", "Soliton Lead", "A bright, singing lead from a leaning cnoidal wave, softly synced, for melodies and hooks that cut through a mix. The mod wheel sweeps the sync up for a vocal edge, bending the pitch moves it too, and hard notes start brighter. M1 sync, M2 lean, M3 the octave below, M4 echo.")
        .wave (A, "Cnoidal Lean", 0.5f).unison (A, 2, 0.1f, 0.7f, 0.5f)
        .warp (A, WarpMode::SyncSmooth, 0.1f)
        .wave (B, "Cnoidal", 0.3f, 0.35f).tune (B, -1)
        .mod (M::ModWheel, warpOf (A), 0.5f)
        .mod (M::PitchBend, warpOf (A), 0.2f)
        .mod (M::Velocity, warpOf (A), 0.2f)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.005f, 0.4f, 0.9f, 0.2f)
        .mono (0.06f)
        .delay (EighthD, 0.35f, 0.18f).reverb (0.15f, 2.0f)
        .macro (0, "SYNC").mod (M::Macro1, warpOf (A), 0.5f)
        .macro (1, "LEAN").mod (M::Macro2, pos (A), 0.5f)
        .macro (2, "OCTAVE").mod (M::Macro3, level (B), 0.4f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.35f)
        .tags ({ "bright", "cnoidal", "warp", "unison", "wavetable", "mod-wheel", "velocity", "glide", "mono" });

    b.add ("Lead", "Overtone Lead", "An airy, droning throat-singing lead: a voice with one high overtone that the mod wheel steers up the harmonic series, for ambient and film score. Slow glide between notes; hard notes sound more nasal. M1 overtone, M2 nasal, M3 space.")
        .wave (A, "Overtone Singer", 0.2f).phase (A, 0.0f, 0.3f)
        .wave (B, "Glottal", 0.3f, 0.3f)
        .mod (M::ModWheel, pos (A), 0.7f)
        .mod (M::Velocity, pos (B), 0.4f)
        .filter (0, FT::LP12, 6000.0f, 0.1f, 0.0f, 0.3f)
        .autoVibrato (15.0f, 5.0f, 0.5f, 0.8f)
        .env (0, 0.06f, 0.4f, 0.9f, 0.3f)
        .mono (0.12f)
        .reverb (0.3f, 3.0f, 0.7f)
        .macro (0, "OVERTONE").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "NASAL").mod (M::Macro2, pos (B), 0.5f).mod (M::Macro2, level (B), 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbDecay, 0.15f)
        .tags ({ "airy", "organic", "ambient", "cinematic", "wavetable", "mod-wheel", "velocity", "glide", "mono" });

    b.add ("Lead", "Lone Lament", "A dark, mournful solo lead for film score, low and slow, with a little breath: the mod wheel adds an edge, aftertouch deepens vibrato, soft notes start slower. M1 edge, M2 vibrato speed, M3 hall.")
        .wave (A, "Cello", 0.2f).phase (A, 0.0f, 1.0f)
        .mod (M::ModWheel, pos (A), 0.7f)
        .noise (NoiseType::Pink, 0.04f, 0.2f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.5f)
        .lfoHz (0, LfoShape::sine(), 5.0f, LfoMode::Trigger).lfoFade (0, 0.3f, 0.6f).mod (M::Lfo1, fine (A), ct (12.0f))
        .lfoHz (1, LfoShape::sine(), 5.5f, LfoMode::Trigger).mod (M::Lfo2, fine (A), ct (25.0f), M::Aftertouch)
        .mod (M::Velocity, envP (0, EnvP::Attack), -0.15f)
        .env (0, 0.25f, 0.5f, 0.9f, 0.4f)
        .mono (0.08f)
        .reverb (0.3f, 3.0f, 0.7f)
        .macro (0, "EDGE").mod (M::Macro1, pos (A), 0.4f).mod (M::Macro1, pid::NoiseLevel, 0.1f)
        .macro (1, "VIBRATO").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "HALL").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbDecay, 0.15f)
        .tags ({ "warm", "cinematic", "dark", "wavetable", "aftertouch", "mod-wheel", "velocity", "glide", "mono" });

    // =========================================================================================
    // Pad
    // =========================================================================================
    b.add ("Pad", "Cnoidal Tide", "A lush, wide, evolving wavetable pad: two cnoidal waves in side-by-side filters, low-pass on the left and band-pass on the right, for ambient and slow chords. A slow tide moves both tables from smooth to crested; the mod wheel speeds it up. M1 tide depth, M2 crest, M3 band, M4 space.")
        .wave (A, "Cnoidal", 0.2f).unison (A, 3, 0.15f, 0.7f, 0.8f)
        .wave (B, "Cnoidal Pair", 0.3f, 0.7f).tune (B, 0, 0, 7.0f).unison (B, 2, 0.15f).toFilter2 (B)
        .parallel()
        .filter (0, FT::LP24, 1500.0f, 0.15f, 0.0f, 0.3f).f (0, FltP::Pan, -0.5f)
        .filter (1, FT::BP12, 1200.0f, 0.3f, 0.0f, 0.3f).f (1, FltP::Pan, 0.5f)
        .lfoHz (0, LfoShape::sine(), 0.06f, LfoMode::Free)
        .modUni (M::Lfo1, pos (A), 0.5f, M::Macro1).modUni (M::Lfo1, pos (B), 0.5f, M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 3.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.8f, 1.0f, 1.0f, 2.2f)
        .chorus (0.3f).reverb (0.35f, 4.5f, 0.75f)
        .macro (0, "TIDE", 0.8f)
        .macro (1, "CREST").mod (M::Macro2, pos (A), 0.3f).mod (M::Macro2, pos (B), 0.3f)
        .macro (2, "BAND").mod (M::Macro3, cut (1), oct (2.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "evolving", "lush", "wide", "ambient", "cnoidal", "parallel-filter", "unison", "wavetable", "mod-wheel", "velocity" });

    b.add ("Pad", "Prime Air", "An airy, glassy ambient pad of prime-numbered and Fibonacci partials, slightly and pleasantly out of tune with each other, swelling in slowly. Press into the keys (aftertouch) to brighten it; the mod wheel adds a slow shimmer. M1 partials, M2 air, M3 space.")
        .wave (A, "Prime Partials", 0.2f).unison (A, 3, 0.12f, 0.7f, 0.9f)
        .wave (B, "Fibonacci", 0.3f, 0.6f).tune (B, 1)
        .noise (NoiseType::Pink, 0.0f, 0.4f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .lfoHz (0, LfoShape::triangle(), 0.15f, LfoMode::Free).mod (M::Lfo1, pos (B), 0.3f, M::ModWheel)
        .env (0, 1.2f, 1.0f, 1.0f, 2.5f)
        .chorus (0.25f)
        .tape (0.08f, 0.04f, 0.25f, 0.0f, 0.15f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.28f, 3.5f, 0.8f, 0.6f).reverbTone (300.0f, 7000.0f, 25.0f)
        .drift (3).modBi (M::Lfo4, pos (A), 0.03f)
        .macro (0, "PARTIALS").mod (M::Macro1, pos (A), 0.5f).mod (M::Macro1, pos (B), 0.4f)
        .macro (1, "AIR").mod (M::Macro2, pid::NoiseLevel, 0.25f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbDecay, 0.15f)
        .tags ({ "airy", "glassy", "ambient", "unison", "wavetable", "aftertouch", "mod-wheel", "velocity" });

    b.add ("Pad", "Bloom Pad", "A warm, lush, evolving stereo pad: odd harmonics bloom on the left and even ones on the right through two blended filters, for wide R&B and ambient chords. The mod wheel morphs the first filter from low-pass toward band-pass. M1 bloom, M2 cutoff, M3 drift speed, M4 space.")
        .wave (A, "Odd Bloom", 0.2f).pan (A, -0.4f).unison (A, 2, 0.12f)
        .wave (B, "Even Bloom", 0.2f, 0.7f).pan (B, 0.4f).unison (B, 2, 0.12f)
        .set (pid::FilterRouting, 0.5f)
        .filter (0, FT::Morph12, 1800.0f, 0.2f, 0.0f, 0.3f)
        .filter (1, FT::LP12, 4000.0f, 0.1f)
        .mod (M::ModWheel, morphOf (0), 0.6f)
        .lfoHz (0, LfoShape::sine(), 0.05f, LfoMode::Free).mod (M::Lfo1, morphOf (0), 0.2f)
        .env (1, 2.0f, 3.0f, 0.4f, 2.0f).mod (M::Env2, pos (A), 0.5f).mod (M::Env2, pos (B), 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.7f, 1.0f, 1.0f, 2.0f)
        .reverb (0.35f, 4.0f)
        .macro (0, "BLOOM").mod (M::Macro1, pos (A), 0.4f).mod (M::Macro1, pos (B), 0.4f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "DRIFT").mod (M::Macro3, lfoRate (0), rateX2 * 3.0f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "r&b", "warm", "evolving", "lush", "wide", "unison", "wavetable", "mod-wheel", "velocity" });

    b.add ("Pad", "Phaser Dawn", "A lush, bright, slow-swelling pad of detuned saws through a phaser whose notches drift slowly like a morning haze, for synthwave and eighties chords. The mod wheel deepens the notches; hard notes are brighter. M1 notches, M2 drift speed, M3 warmth, M4 space.")
        .wave (A, "Dual Saw", 0.6f).unison (A, 4, 0.2f, 0.7f, 0.9f)
        .wave (B, "Analog Saw", 0.5f, 0.5f).tune (B, -1)
        .filter (0, FT::Phaser, 900.0f, 0.5f, 0.0f, 0.2f)
        .filter (1, FT::LP12, 5000.0f, 0.1f)
        .lfoHz (0, LfoShape::triangle(), 0.08f, LfoMode::Free).mod (M::Lfo1, cut (0), oct (1.0f))
        .mod (M::ModWheel, reso (0), 0.4f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .env (0, 0.6f, 1.0f, 1.0f, 1.8f)
        .chorus (0.2f).reverb (0.3f, 3.5f)
        .macro (0, "NOTCHES").mod (M::Macro1, reso (0), 0.4f)
        .macro (1, "DRIFT").mod (M::Macro2, lfoRate (0), rateX2 * 3.0f)
        .macro (2, "WARMTH").mod (M::Macro3, cut (1), -oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lush", "warm", "analog", "synthwave", "bright", "detuned", "unison", "wavetable", "mod-wheel", "velocity" });

    b.add ("Pad", "Breathing Glass", "A soft, glassy MPE pad for ambient chords: each note swells with your own pressure and brightens as you slide upward, so a chord breathes finger by finger. On an ordinary keyboard, aftertouch swells it and the mod wheel brightens it. M1 glass, M2 shimmer, M3 space.")
        .sample (A, "Glass Pad", 0.8f)
        .wave (B, "Glass", 0.3f, 0.4f).tune (B, 1)
        .set (pid::MpeOn, 1.0f)
        .filter (0, FT::LP12, 1500.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Slide, cut (0), oct (2.5f))
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .amp (0.7f).mod (M::Aftertouch, pid::AmpLevel, 0.3f)
        .mod (M::Velocity, level (B), 0.3f)
        .env (0, 0.5f, 1.0f, 1.0f, 2.0f)
        .reverb (0.4f, 5.0f, 0.8f)
        .macro (0, "GLASS").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "SHIMMER").mod (M::Macro2, pos (B), 0.5f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbDecay, 0.15f)
        .tags ({ "glassy", "ambient", "soft", "mpe", "aftertouch", "sample", "wavetable", "mod-wheel", "velocity" });

    // =========================================================================================
    // Keys
    // =========================================================================================
    b.add ("Chords", "Chapel Air", "Soft, hollow, reverent chords in a long hall, warm and gospel-tinged, with a little breath at the start when you play hard. Aftertouch opens the filter; the mod wheel adds a layer an octave up. M1 octave layer, M2 nasal layer, M3 hall.")
        .wave (A, "Pipe Organ", 0.2f).phase (A, 0.0f, 1.0f)
        .wave (B, "Pipe Organ", 0.7f, 0.0f).tune (B, 1)
        .wave (C, "Reed", 0.3f, 0.0f)
        .mod (M::ModWheel, level (B), 0.5f)
        .noise (NoiseType::Pink, 0.0f, 0.2f)
        .env (2, 0.0f, 0.05f, 0.0f, 0.05f).modUni (M::Env3, pid::NoiseLevel, 0.3f, M::Velocity)
        .filter (0, FT::LP12, 3000.0f, 0.05f, 0.0f, 0.5f)
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .env (0, 0.03f, 0.1f, 1.0f, 0.25f)
        .velocity (0.2f)
        .reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "OCTAVE").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "NASAL").mod (M::Macro2, level (C), 0.5f)
        .macro (2, "HALL").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbDecay, 0.2f)
        .tags ({ "vintage", "organic", "hollow", "warm", "soft", "wavetable", "aftertouch", "mod-wheel", "velocity" });

    // =========================================================================================
    // Pluck
    // =========================================================================================
    b.add ("Pluck", "Pixel Pluck", "A bright, short, retro chiptune pluck that steps down from a 4-bit wave as it decays, over a soft triangle; hard notes add more of the triangle's bite. The mod wheel adds vibrato. M1 bits, M2 decay, M3 echo.")
        .wave (A, "Chip Wave").phase (A, 0.0f, 0.0f)
        .wave (B, "Chip Triangle", 0.0f, 0.5f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .env (1, 0.001f, 0.3f, 0.0f, 0.2f).mod (M::Env2, pos (A), 0.8f)
        .mod (M::Velocity, pos (B), 0.5f)
        .env (0, 0.001f, 0.45f, 0.0f, 0.2f)
        .wheelVibrato (30.0f, 6.5f)
        .delay (Eighth, 0.2f, 0.08f)
        .macro (0, "BITS").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "DECAY").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.35f)
        .tags ({ "chiptune", "plucky", "digital", "bright", "short", "dry", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Hollow Pluck", "A bright, hollow pluck: noise struck into a negative comb filter, ringing with odd harmonics only, like a plucked tube. Play hard for a brighter strike. M1 damping, M2 pick, M3 room.")
        .off (A)
        .noise (NoiseType::White, 0.0f, -0.2f, false, 0.0f)
        .env (1, 0.0f, 0.012f, 0.0f, 0.012f).envShape (1, 0.0f, 0.0f, 0.0f).modUni (M::Env2, pid::NoiseLevel, 1.0f)
        .filter (0, FT::CombMinus, 523.25f, 0.99f, 0.0f, 1.0f).morph (0, 0.15f)
        .filter (1, FT::LP12, 5000.0f, 0.05f, 0.1f, 0.5f).gain (1, 12.0f)
        .mod (M::Velocity, morphOf (0), -0.12f)
        .env (0, 0.0005f, 4.0f, 0.0f, 0.5f).envShape (0, 0.0f, -0.2f, -0.45f)
        .voices (10)
        .reverb (0.18f, 1.8f)
        .macro (0, "DAMP").mod (M::Macro1, morphOf (0), 0.5f)
        .macro (1, "PICK").mod (M::Macro2, pid::NoiseColor, -0.7f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "hollow", "plucky", "organic", "bright", "short", "velocity" });

    b.add ("Pluck", "Rubber Pluck", "A rubbery, bouncy FM pluck whose modulator depth and pitch drop together at the start, for playful riffs. Play hard for more twang; the mod wheel adds a bell overtone. M1 twang, M2 ratio, M3 decay, M4 echo.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).phase (B, 0.0f, 0.0f).tune (B, 1)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .env (1, 0.001f, 0.2f, 0.0f, 0.15f).mod (M::Env2, xmodOf (A), 0.35f).mod (M::Env2, pitch (A), st (2.0f))
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .wave (C, "FM 7-2", 0.3f, 0.0f).tune (C, 2)
        .mod (M::ModWheel, level (C), 0.3f)
        .env (0, 0.001f, 0.5f, 0.0f, 0.25f)
        .delay (EighthD, 0.3f, 0.15f).reverb (0.15f, 1.5f)
        .macro (0, "TWANG").mod (M::Macro1, xmodOf (A), 0.3f)
        .macro (1, "RATIO").mod (M::Macro2, pitch (B), st (7.0f))
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.35f)
        .tags ({ "plucky", "bright", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Barking Bend", "A warm, mellow struck synth pluck that bends and barks when you dig in and rings on as the note holds, for neo-soul, R&B and lo-fi. The mod wheel adds a stereo tremolo. M1 bark, M2 ring, M3 chorus, M4 room.")
        .wave (A, "Tine Decay").phase (A, 0.0f, 0.0f)
        .warp (A, WarpMode::BendBoth, 0.0f)
        .mod (M::Velocity, warpOf (A), 0.4f)
        .env (1, 1.5f, 0.1f, 1.0f, 0.5f).mod (M::Env2, pos (A), 0.7f)
        .wave (B, "Sine", 0.0f, 0.3f).phase (B, 0.0f, 0.0f)
        .env (0, 0.001f, 3.0f, 0.0f, 0.35f).envShape (0, 0.0f, -0.35f, -0.45f)
        .velocity (0.7f)
        .lfoHz (0, LfoShape::sine(), 4.5f, LfoMode::Free).modBi (M::Lfo1, pid::VoicePan, 0.6f, M::ModWheel)
        .chorus (0.0f, 0.5f, 0.4f).reverb (0.16f, 1.6f)
        .macro (0, "BARK").mod (M::Macro1, warpOf (A), 0.4f)
        .macro (1, "RING").mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "CHORUS", 0.5f).mod (M::Macro3, pid::ChorusMix, 0.6f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "r&b", "warm", "percussive", "warp", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Bells
    // =========================================================================================
    b.add ("Bells", "Tropic Ping", "A short, metallic, slightly sour struck tone whose partials ring under the stick, for tropical pop, dancehall and bouncy hip-hop melodies. Play hard for a harder stick; the mod wheel adds a roll. M1 ring, M2 stick, M3 room.")
        .wave (A, "Steel Pan", 0.2f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.15f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.4f)
        .mod (M::Velocity, pos (A), 0.3f)
        .env (0, 0.001f, 1.2f, 0.0f, 0.5f).envShape (0, 0.0f, -0.4f, -0.45f)
        .lfoHz (0, LfoShape::triangle(), 11.0f, LfoMode::Trigger).modBi (M::Lfo1, pid::AmpLevel, 0.4f, M::ModWheel)
        .reverb (0.2f, 1.8f)
        .macro (0, "RING").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "STICK").mod (M::Macro2, pos (A), 0.4f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbSize, 0.3f)
        .tags ({ "metallic", "bright", "organic", "percussive", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Wood Bars", "A short, warm sampled marimba over a mallet tone, woody when soft and brighter when hit hard, for trap and hip-hop melodies, afrobeats and pop. M1 resonators, M2 strike, M3 room.")
        .sample (A, "Marimba", 0.7f)
        .wave (B, "Mallet Decay", 0.2f, 0.0f)
        .mod (M::Velocity, level (B), 0.5f)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.5f).mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 1.0f, 0.0f, 0.4f)
        .reverb (0.2f, 1.6f)
        .macro (0, "RESONATE").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "STRIKE").mod (M::Macro2, pos (B), 0.5f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbSize, 0.3f)
        .tags ({ "organic", "warm", "percussive", "hip-hop", "trap", "short", "sample", "wavetable", "velocity" });

    b.add ("Bells", "Cluster Chime", "Bright, metallic wind-chime clusters that shimmer on every strike, a metal wavetable amplitude-modulated by a high partner, for ambient, film and sparkly intros. Play hard for more shimmer. M1 metal, M2 ratio, M3 decay, M4 space.")
        .wave (A, "Metal Cluster", 0.3f).phase (A, 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2, 7)
        .xmod (A, XmodMode::AM, XmodSrc::OscB, 0.3f)
        .mod (M::Velocity, xmodOf (A), 0.3f)
        .env (0, 0.001f, 2.5f, 0.0f, 2.0f)
        .delay (Quarter, 0.3f, 0.15f).reverb (0.35f, 4.0f, 0.75f)
        .macro (0, "METAL").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "RATIO").mod (M::Macro2, pitch (B), st (5.0f))
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "metallic", "glassy", "bright", "ambient", "wavetable", "velocity" });

    // =========================================================================================
    // Strings
    // =========================================================================================
    b.add ("Pad", "Silk Drift", "A slow, dark, lush pad of a sampled analog ensemble and drifting pulse waves, thinned by a high-pass, that fades in and lingers, for ambient beds. The mod wheel brings up the pulses; hard notes are brighter. M1 brightness, M2 drift speed, M3 thin, M4 hall.")
        .sample (A, "Analog Strings", 0.7f)
        .wave (B, "Square", 0.0f, 0.35f).warp (B, WarpMode::Pwm, 0.3f).unison (B, 3, 0.2f, 0.7f, 0.9f)
        .lfoHz (0, LfoShape::triangle(), 0.3f, LfoMode::Free).mod (M::Lfo1, warpOf (B), 0.25f)
        .mod (M::ModWheel, level (B), 0.5f)
        .filter (0, FT::LP12, 1800.0f, 0.1f, 0.0f, 0.3f)
        .filter (1, FT::LadderHP24, 120.0f, 0.1f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.8f, 1.0f, 1.0f, 2.2f)
        .chorus (0.3f).reverb (0.38f, 4.5f, 0.8f)
        .macro (0, "BRIGHT").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "DRIFT").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "THIN").mod (M::Macro3, cut (1), oct (2.5f))
        .macro (3, "HALL").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "lush", "warm", "analog", "warp", "unison", "sample", "wavetable", "mod-wheel", "velocity" });

    // =========================================================================================
    // Arp
    // =========================================================================================
    b.add ("Arp", "Fall and Rise", "Thin, buzzing, plucky pulses that fall two octaves and climb back up in sixteenths (Down / Up) while you hold a chord, each plucked by the filter. Play hard for brighter notes. M1 cutoff, M2 length, M3 echo, M4 space.")
        .wave (A, "Gauss Pulse", 0.3f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, -1)
        .arp (ArpMode::DownUp, Sixteenth, 0.5f, 2)
        .filter (0, FT::LP24, 900.0f, 0.3f, 0.0f, 0.4f)
        .env (1, 0.001f, 0.18f, 0.0f, 0.12f).mod (M::Env2, cut (0), oct (3.0f))
        .mod (M::Velocity, cut (0), oct (1.2f))
        .env (0, 0.001f, 0.35f, 0.0f, 0.2f)
        .delay (EighthD, 0.4f, 0.25f).reverb (0.3f, 3.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "plucky", "bright", "thin", "rhythmic", "arp", "wavetable", "velocity" });

    b.add ("Arp", "Cartridge Run", "A bright, buzzy 8-bit chiptune arp: hold a chord and a saw races up and down three octaves in thirty-seconds, the way old game music faked chords. Play hard for a brighter wave. M1 duty, M2 gate, M3 echo.")
        .wave (A, "Chip Saw").phase (A, 0.0f, 0.0f)
        .arp (ArpMode::UpDown, ThirtySecond, 0.6f, 3)
        .mod (M::Velocity, pos (A), 0.5f)
        .env (0, 0.001f, 0.2f, 0.6f, 0.05f)
        .dist (DistType::Bitcrush, 0.3f, 0.5f)
        .delay (Eighth, 0.3f, 0.18f)
        .macro (0, "DUTY").mod (M::Macro1, pos (A), 0.6f)
        .macro (1, "GATE").mod (M::Macro2, envP (0, EnvP::Sustain), -0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.35f)
        .tags ({ "chiptune", "digital", "bright", "rhythmic", "arp", "wavetable", "velocity" });

    b.add ("Arp", "Collision Arp", "A glassy, evolving arpeggio of colliding waves: hold a chord and soliton collisions rise in eighths, the higher notes colliding harder. The mod wheel opens the filter. M1 collide, M2 cutoff, M3 echo, M4 space.")
        .wave (A, "Soliton Collision", 0.2f).unison (A, 2, 0.1f)
        .mod (M::KeyTrack, pos (A), 0.4f)
        .arp (ArpMode::Up, Eighth, 0.6f, 2)
        .filter (0, FT::LP24, 1500.0f, 0.2f, 0.0f, 0.4f)
        .env (1, 0.001f, 0.25f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (2.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .env (0, 0.002f, 0.4f, 0.3f, 0.2f)
        .delay (QuarterD, 0.4f, 0.2f).reverb (0.25f, 2.5f)
        .macro (0, "COLLIDE").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "evolving", "experimental", "long", "cnoidal", "arp", "unison", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Sequence
    // =========================================================================================
    b.add ("Sequence", "Choir Gate", "A rhythmic, chopped choir: hold a chord and a choir singing \"eh\" is gated into a syncopated sixteenth pattern, with a vowel layer opening on the accents. Hard notes bring the vowel layer up. M1 softer gate, M2 vowel, M3 echo, M4 space.")
        .sample (A, "Choir Ehh", 0.8f)
        .wave (B, "Vowel Shift", 0.3f, 0.4f).unison (B, 2, 0.12f)
        .seq (0, { 1, -1, 1, 1,  -1, 1, -1, 1,  1, -1, 1, -1,  1, 1, -1, 1 }, Sixteenth).seqSlidesAll (0)
        .amp (0.5f).modBi (M::Seq1, pid::AmpLevel, 0.5f)
        .seq (1, { 1, -0.5f, -0.5f, 0.3f }, Sixteenth)
        .modBi (M::Seq2, pos (B), 0.3f)
        .mod (M::Velocity, level (B), 0.3f)
        .env (0, 0.01f, 1.0f, 1.0f, 0.4f)
        .voices (8)
        .delay (EighthD, 0.35f, 0.2f).reverb (0.3f, 3.0f)
        .macro (0, "SOFTEN").mod (M::Macro1, seqParam (0, SeqP::Glide), 0.4f)
        .macro (1, "VOWEL").mod (M::Macro2, pos (B), 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "rhythmic", "trance", "bright", "sequencer", "sample", "wavetable", "unison", "velocity" });

    b.add ("Sequence", "Quantize Walk", "A glitchy, stair-stepped digital sequence: hold a note and the wave turns from smooth to stepped and back on every sixteenth. Hard notes are brighter. M1 step depth, M2 cutoff, M3 drive.")
        .wave (A, "Triangle").warp (A, WarpMode::Quantize, 0.45f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .seq (0, { -1, 0.6f, -0.4f, 1, -0.8f, 0.2f, 0.8f, -0.2f }, Sixteenth, SeqMode::Trigger)
        .modBi (M::Seq1, warpOf (A), 0.45f, M::Macro1)
        .filter (0, FT::LP12, 4000.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.005f, 1.0f, 1.0f, 0.2f)
        .dist (DistType::SoftClip, 0.2f, 0.5f)
        .delay (EighthD, 0.3f, 0.15f)
        .macro (0, "DEPTH", 1.0f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "digital", "glitchy", "rhythmic", "experimental", "sequencer", "warp", "wavetable", "velocity" });

    b.add ("Sequence", "Euclid Bass", "A dark, shifting techno bass sequence: hold one low key and five hits spread over eight sixteenths while the filter rides a cycle of seven, so the line keeps moving against itself. Hard notes open it. M1 cutoff, M2 resonance, M3 softer hits, M4 drive.")
        .wave (A, "Analog Square", 0.5f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.5f)
        .filter (0, FT::LadderLP24, 300.0f, 0.5f, 0.3f, 0.3f)
        .seq (0, { 1, -1, 1, 1, -1, 1, 1, -1 }, Sixteenth, SeqMode::Trigger).seqSlidesAll (0)
        .amp (0.5f).modBi (M::Seq1, pid::AmpLevel, 0.5f)
        .seq (1, { -1, -0.5f, 0.0f, 0.5f, 1.0f, 0.3f, -0.3f }, Eighth, SeqMode::Trigger)
        .modBi (M::Seq2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f)
        .dist (DistType::Tube, 0.25f, 0.6f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "SOFTEN").mod (M::Macro3, seqParam (0, SeqP::Glide), 0.4f)
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.5f)
        .tags ({ "techno", "rhythmic", "dark", "punchy", "dry", "sequencer", "wavetable", "velocity", "mono" });

    // =========================================================================================
    // Texture
    // =========================================================================================
    b.add ("Texture", "Cricket Field", "An airy summer-night texture of crickets and insects in drifting granular clouds over a soft wind, never quite repeating, for ambient beds, intros and interludes. The mod wheel thickens the insects. M1 density, M2 wind, M3 space.")
        .grain (A, "Night Insects", 0.3f, 0.12f, 20.0f, 0.9f).cloud (A, 0.5f, 0.05f, 0.2f, 1.0f)
        .sample (B, "Wind", 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.1f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.2f)
        .mod (M::ModWheel, oscParam (A, OscP::GrnDensity), 0.3f)
        .env (0, 1.0f, 1.0f, 1.0f, 2.0f)
        .reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "DENSITY").mod (M::Macro1, oscParam (A, OscP::GrnDensity), 0.3f)
        .macro (1, "WIND").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "organic", "airy", "evolving", "granular", "sample", "mod-wheel" });

    b.add ("Texture", "Hearth", "A warm, organic texture of a fire crackling in a room while gusts of wind pass outside, for cosy lo-fi beats, intros and ambient beds. Low keys make a big fire, high keys a small one. M1 flames, M2 wind, M3 warmth.")
        .sample (A, "Fire", 0.8f)
        .sample (B, "Wind Gusts", 0.4f)
        .filter (0, FT::LP12, 6000.0f, 0.1f)
        .env (0, 0.8f, 1.0f, 1.0f, 1.5f)
        .reverb (0.2f, 1.5f, 0.4f)
        .macro (0, "FLAMES").mod (M::Macro1, level (A), 0.2f)
        .macro (1, "WIND").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "WARMTH").mod (M::Macro3, cut (0), -oct (2.5f))
        .tags ({ "organic", "noisy", "warm", "lo-fi", "ambient", "sample" });

    // =========================================================================================
    // FX
    // =========================================================================================
    b.add ("FX", "Underwater", "A bubbly underwater rise: hold a key and bubbles climb in pitch through a rising band-pass, as if surfacing over three seconds, for transitions and intros. The mod wheel shakes the filter. M1 faster rise, M2 bubbles, M3 depth.")
        .sample (A, "Bubbles", 0.8f)
        .grain (B, "Bubbles", 0.4f, 0.05f, 30.0f, 0.5f).cloud (B, 0.6f, 0.3f, 0.0f, 1.0f)
        .env (1, 3.0f, 0.1f, 1.0f, 1.0f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .filter (0, FT::BP24, 600.0f, 0.4f)
        .mod (M::Env2, cut (0), oct (3.0f))
        .lfoHz (0, LfoShape::sine(), 3.0f, LfoMode::Free).mod (M::Lfo1, cut (0), oct (0.5f), M::ModWheel)
        .env (0, 0.3f, 1.0f, 1.0f, 1.5f)
        .reverb (0.35f, 3.0f, 0.6f, 0.7f)
        .macro (0, "RISE").mod (M::Macro1, envP (1, EnvP::Attack), -0.2f)
        .macro (1, "BUBBLES").mod (M::Macro2, oscParam (B, OscP::GrnDensity), 0.3f)
        .macro (2, "DEPTH").mod (M::Macro3, cut (0), -oct (2.0f))
        .tags ({ "experimental", "organic", "ambient", "sample", "granular", "mod-wheel" });

    b.add ("FX", "Glitch Burst", "A bright, glitchy digital burst: hold a key and bitwise, stepped waves flip and scramble on a random thirty-second step over digital noise, now and then caught repeating a sixteenth, for glitch beats and transitions. M1 scramble rate, M2 flip, M3 crush, M4 stutter.")
        .wave (A, "Bitwise").warp (A, WarpMode::Flip, 0.3f)
        .wave (B, "Data Steps", 0.5f, 0.5f).tune (B, 1)
        .noise (NoiseType::Digital, 0.15f)
        .lfo (0, LfoShape::sawUp(), ThirtySecond, LfoMode::Free).lfoRandom (0, false)
        .mod (M::Lfo1, pos (A), 0.5f).mod (M::Lfo1, pos (B), 0.5f).mod (M::Lfo1, warpOf (A), 0.3f)
        .env (0, 0.001f, 1.0f, 1.0f, 0.1f)
        .dist (DistType::Downsample, 0.3f, 0.6f)
        .stutter (Sixteenth, 0.5f, 4, 0.2f, 0.25f)
        .delay (Sixteenth, 0.4f, 0.2f)
        .macro (0, "RATE").mod (M::Macro1, lfoRate (0), rateX2 * 2.0f)
        .macro (1, "FLIP").mod (M::Macro2, warpOf (A), 0.5f)
        .macro (2, "CRUSH").mod (M::Macro3, pid::DistDrive, 0.5f)
        .macro (3, "STUTTER").mod (M::Macro4, pid::StutChance, 0.45f)
        .tags ({ "glitchy", "digital", "experimental", "bright", "noisy", "warp", "wavetable" });

    // =========================================================================================
    // Drums - every key plays the same drum
    // =========================================================================================
    b.add ("Drums", "Crack Snare", "A tight, bright, punchy snare: a cracking hit and a rounder one together with a clap and bright noise on top, for trap, pop and house backbeats. Hard hits get more noise. Every key plays the same drum. M1 snares, M2 clap, M3 decay, M4 room.")
        .sample (A, "Snare Crack", 1.0f).fixedPitch (A)
        .sample (B, "Snare", 0.7f).fixedPitch (B)
        .sample (C, "Clap", 0.0f).fixedPitch (C)
        .noise (NoiseType::Blue, 0.0f)
        .env (2, 0.0f, 0.15f, 0.0f, 0.1f).modUni (M::Env3, pid::NoiseLevel, 0.4f, M::Velocity)
        .env (0, 0.0005f, 0.5f, 0.0f, 0.2f)
        .mono (0.0f, false).velocity (0.6f)
        .reverb (0.15f, 0.8f, 0.3f)
        .macro (0, "SNARES").mod (M::Macro1, pid::NoiseLevel, 0.3f)
        .macro (1, "CLAP").mod (M::Macro2, level (C), 0.6f)
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "punchy", "bright", "percussive", "hip-hop", "trap", "sample", "velocity", "mono" });

    b.add ("Drums", "Shaker Hat", "A bright hi-hat with a shaker in it: soft hits are a closed tick, hard ones open up, for house, pop and hip-hop grooves. A new hit chokes the last. Every key plays the same drum. M1 open, M2 shaker, M3 tone.")
        .sample (A, "Closed Hat", 1.0f).fixedPitch (A)
        .sample (B, "Shaker", 0.4f).fixedPitch (B)
        .sample (C, "Open Hat", 0.0f).fixedPitch (C)
        .mod (M::Velocity, level (C), 0.6f)
        .filter (0, FT::HP12, 1500.0f, 0.1f)
        .env (0, 0.0005f, 0.6f, 0.0f, 0.15f)
        .mono (0.0f, false)
        .macro (0, "OPEN").mod (M::Macro1, level (C), 0.4f)
        .macro (1, "SHAKER").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .tags ({ "bright", "percussive", "rhythmic", "dry", "sample", "velocity", "mono" });

    // =========================================================================================
    // Vocal
    // =========================================================================================
    b.add ("Vocal", "Hum Open", "A soft, airy choir humming with closed lips, for R&B and ambient beds; the mod wheel opens their mouths to \"ah\" and hard notes start more open. M1 open, M2 choir, M3 space.")
        .wave (A, "Hum to Ah").unison (A, 3, 0.12f, 0.7f, 0.8f)
        .sample (B, "Choir Ohh", 0.5f)
        .mod (M::ModWheel, pos (A), 0.8f)
        .mod (M::Velocity, pos (A), 0.25f)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .autoVibrato (10.0f, 5.0f, 0.4f, 1.0f)
        .env (0, 0.25f, 1.0f, 1.0f, 1.0f)
        .reverb (0.35f, 3.5f, 0.75f)
        .macro (0, "OPEN").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "CHOIR").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.35f).mod (M::Macro3, pid::ReverbDecay, 0.15f)
        .tags ({ "r&b", "airy", "soft", "unison", "wavetable", "sample", "mod-wheel", "velocity" });

    b.add ("Vocal", "Breath Choir", "An airy, dreamy, breathy choir singing \"ee\" with whispers around it, slowly swelling and opening on each note, for ambient and R&B intros; aftertouch adds breath. The mod wheel brightens it. M1 breath, M2 whisper, M3 brightness, M4 space.")
        .sample (A, "Choir Eeh", 0.8f)
        .sample (B, "Breath", 0.0f)
        .sample (C, "Whisper", 0.25f)
        .filter (0, FT::LP12, 800.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Env1, cut (0), oct (2.5f))
        .mod (M::Aftertouch, level (B), 0.4f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .env (0, 0.6f, 1.0f, 1.0f, 1.5f)
        .reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "BREATH").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "WHISPER").mod (M::Macro2, level (C), 0.4f)
        .macro (2, "BRIGHT").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "airy", "dreamy", "ambient", "r&b", "sample", "aftertouch", "mod-wheel", "velocity" });

    // =========================================================================================
    // Chords
    // =========================================================================================
    b.add ("Chords", "Deep Stab", "A short, dark chord stab that vanishes into a long, filtered echo, for dub techno, deep house and moody minimal grooves. Play hard to open the filter; the mod wheel opens the echo's tone. M1 cutoff, M2 echo feedback, M3 length.")
        .wave (A, "Analog Saw", 0.5f).unison (A, 2, 0.12f, 0.7f, 0.7f)
        .wave (B, "Analog Square", 0.5f, 0.5f).tune (B, 0, 0, 6.0f)
        .filter (0, FT::LP24, 600.0f, 0.3f, 0.1f, 0.3f)
        .env (1, 0.001f, 0.18f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.5f))
        .env (0, 0.002f, 0.25f, 0.0f, 0.15f)
        .delay (QuarterD, 0.6f, 0.35f).delayTone (300.0f, 2500.0f)
        .mod (M::ModWheel, pid::DelayHighCut, 0.4f)
        .reverb (0.2f, 2.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "FEEDBACK").mod (M::Macro2, pid::DelayFb, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .tags ({ "techno", "dark", "short", "house", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Neon Chords", "Warm, lush eighties chords from two PWM pulse waves sweeping slowly against each other in a wide chorus, for synthwave, retro pop and R&B. Hard notes open the filter; the mod wheel speeds the sweep. M1 width, M2 cutoff, M3 chorus depth, M4 space.")
        .wave (A, "Square").warp (A, WarpMode::Pwm, 0.3f).unison (A, 2, 0.1f)
        .wave (B, "Square", 0.0f, 0.6f).warp (B, WarpMode::Pwm, 0.5f).tune (B, 0, 0, -7.0f)
        .lfoHz (0, LfoShape::triangle(), 0.4f, LfoMode::Free).mod (M::Lfo1, warpOf (A), 0.25f)
        .lfoHz (1, LfoShape::triangle(), 0.27f, LfoMode::Free).mod (M::Lfo2, warpOf (B), 0.25f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LP24, 2200.0f, 0.15f, 0.0f, 0.3f)
        .env (1, 0.005f, 0.6f, 0.4f, 0.4f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.005f, 1.0f, 0.8f, 0.5f)
        .chorus (0.5f, 0.5f, 0.6f).reverb (0.25f, 2.5f)
        .macro (0, "WIDTH").mod (M::Macro1, warpOf (A), 0.4f).mod (M::Macro1, warpOf (B), 0.3f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "synthwave", "pop", "r&b", "warm", "analog", "wide", "lush", "warp", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Supersaw Stab", "A bright, wide supersaw chord stab of seven detuned saws, punchy at the front and wide behind, for trance, EDM drops and big pop hooks. Hard notes open it; the mod wheel adds the octave above. M1 detune, M2 cutoff, M3 length, M4 space.")
        .wave (A, "Saw").unison (A, 7, 0.3f, 0.75f, 1.0f)
        .wave (B, "Saw", 0.0f, 0.0f).tune (B, 1).unison (B, 3, 0.25f)
        .mod (M::ModWheel, level (B), 0.5f)
        .filter (0, FT::LP12, 7000.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.001f, 0.25f, 0.3f, 0.3f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.002f, 0.35f, 0.15f, 0.25f)
        .delay (EighthD, 0.35f, 0.2f).reverb (0.3f, 3.0f)
        .macro (0, "DETUNE").mod (M::Macro1, detuneOf (A), 0.3f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "trance", "pop", "bright", "wide", "punchy", "detuned", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Sync Swell", "Bright eighties synth chords: octave-stacked saws with a synced bite on every note and a filter that swells open behind it, for synthwave and retro pop. Aftertouch swells it further; the mod wheel adds vibrato; hard notes bite more. M1 bite, M2 slower attack, M3 detune, M4 hall.")
        .wave (A, "Octave Saw", 0.4f).unison (A, 4, 0.18f, 0.7f, 0.8f)
        .warp (A, WarpMode::Sync, 0.0f)
        .env (1, 0.001f, 0.25f, 0.0f, 0.2f).mod (M::Env2, warpOf (A), 0.35f)
        .mod (M::Velocity, warpOf (A), 0.2f)
        .wave (B, "Power Stack", 0.3f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 1100.0f, 0.15f, 0.1f, 0.4f)
        .env (2, 0.12f, 0.6f, 0.55f, 0.3f).mod (M::Env3, cut (0), oct (2.5f))
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .wheelVibrato (18.0f, 5.5f)
        .env (0, 0.06f, 0.5f, 0.9f, 0.3f)
        .reverb (0.25f, 2.5f)
        .macro (0, "BITE").mod (M::Macro1, warpOf (A), 0.4f)
        .macro (1, "SWELL").mod (M::Macro2, envP (0, EnvP::Attack), 0.3f)
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "HALL").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "bright", "analog", "synthwave", "pop", "warp", "unison", "wavetable", "aftertouch", "mod-wheel", "velocity" });

    // =========================================================================================
    // Cinematic - play around C3
    // =========================================================================================
    b.add ("Cinematic", "Braam Wall", "A huge, dark trailer braam and low choir swelling together over an impact at the start, the filter slowly opening, for film score and epic intros. Play around C3. M1 slower swell, M2 choir, M3 impact, M4 hall.")
        .sample (A, "Braam", 0.8f).tune (A, -1)
        .sample (B, "Bass Choir", 0.4f).tune (B, -1)
        .sample (C, "Impact", 0.5f).fixedPitch (C)
        .filter (0, FT::LP24, 400.0f, 0.2f, 0.2f, 0.3f)
        .env (3, 2.0f, 1.0f, 1.0f, 2.0f).mod (M::Env4, cut (0), oct (4.0f))
        .env (0, 0.01f, 1.0f, 1.0f, 3.0f)
        .dist (DistType::Tape, 0.3f, 0.5f)
        .reverb (0.35f, 6.0f, 0.9f)
        .macro (0, "SWELL").mod (M::Macro1, envP (3, EnvP::Attack), 0.3f)
        .macro (1, "CHOIR").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "IMPACT").mod (M::Macro3, level (C), 0.4f)
        .macro (3, "HALL").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "cinematic", "dark", "aggressive", "long", "sample" });

    b.add ("Cinematic", "Dread Bed", "A dark, eerie tension bed: a dark loop with granular metal scraping through it and a reverse swell rising into each note, for horror and thriller cues. M1 scrape, M2 swell, M3 darkness, M4 hall.")
        .sample (A, "Tension Bed", 1.0f)
        .grain (B, "Metal Scrape", 0.3f, 0.2f, 12.0f, 0.4f).cloud (B, 0.5f, 0.1f, 0.1f, 1.0f)
        .sample (C, "Reverse Swell", 0.0f)
        .lfoHz (0, LfoShape::sine(), 0.07f, LfoMode::Free).mod (M::Lfo1, pos (B), 0.3f)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.2f)
        .env (0, 1.5f, 1.0f, 1.0f, 3.0f)
        .reverb (0.4f, 6.0f, 0.9f)
        .macro (0, "SCRAPE").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "SWELL", 0.5f).mod (M::Macro2, level (C), 0.6f)
        .macro (2, "DARK").mod (M::Macro3, cut (0), -oct (2.5f))
        .macro (3, "HALL").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "cinematic", "eerie", "dark", "long", "granular", "sample" });
}

} // namespace cnoidal::bank
