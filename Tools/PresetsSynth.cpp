// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory bank, part 1: Templates, Bass, Lead, Pluck, Keys, Brass.
#include "PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addSynthSounds (Bank& b)
{
    // =========================================================================================
    // Templates
    // =========================================================================================
    b.add ("Templates", "Init", "A plain sine wave with everything else switched off. The starting point for a new sound.");

    b.add ("Templates", "Basic Saw", "One saw wave through the low-pass filter. M1 opens the filter.")
        .wave (A, "Basic Shapes", 0.5f)
        .filter (0, FT::LP24, 400.0f, 0.15f)
        .macro (0, "CUTOFF", 0.6f).mod (M::Macro1, cut (0), oct (5.5f));

    b.add ("Templates", "Basic Sampler", "One sample with nothing added. Pick another from the menu above the display.")
        .sample (A, "Felt Piano")
        .env (0, 0.001f, 1.5f, 1.0f, 0.35f);

    b.add ("Templates", "Basic Granular", "A granular cloud made from a choir. M1 moves through the sample, M2 scatters the grains.")
        .grain (A, "Choir Aah", 0.3f, 0.14f, 28.0f, 1.0f).cloud (A, 0.25f, 0.0f, 0.15f, 0.8f)
        .env (0, 0.25f, 0.6f, 1.0f, 0.9f)
        .reverb (0.25f, 3.0f)
        .macro (0, "POSITION").mod (M::Macro1, pos (A), 0.6f)
        .macro (1, "SPRAY").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.6f);

    b.add ("Templates", "Basic FM", "Two sine waves: oscillator B bends the phase of oscillator A. M1 sets how much, M2 retunes the modulator.")
        .wave (A, "Sine").wave (B, "Sine", 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.15f)
        .env (1, 0.001f, 0.5f, 0.2f, 0.3f).mod (M::Env2, xmodOf (A), 0.3f)
        .macro (0, "INDEX").mod (M::Macro1, xmodOf (A), 0.4f)
        .macro (1, "RATIO").mod (M::Macro2, pitch (B), st (24.0f));

    // =========================================================================================
    // Bass
    // =========================================================================================
    b.add ("Bass", "Sub Pressure", "A pure, deep sub bass with a little saturation: the clean low end under trap, drill and R&B. M1 adds harmonics so it reads on small speakers, M2 adds drive.")
        .wave (A, "Sub Bass", 0.15f).phase (A, 0.0f, 0.0f)
        .env (0, 0.003f, 0.5f, 0.9f, 0.14f)
        .mono (0.05f)
        .dist (DistType::Tube, 0.2f, 0.6f)
        .macro (0, "HARMONICS").mod (M::Macro1, pos (A), 0.6f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.5f)
        .tags ({ "hip-hop", "trap", "drill", "r&b", "clean", "deep", "smooth", "sub", "dry", "wavetable", "mono" });

    b.add ("Bass", "Reese Engine", "A dark reese bass of slowly beating detuned saws, spread wide above and kept mono below 140 Hz, for drum and bass, dark garage and moody trap. M1 opens the filter, M2 widens the detune, M3 adds a phaser.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 3, 0.32f, 0.8f, 0.25f)
        .wave (B, "Basic Shapes", 0.5f, 0.7f).tune (B, 0, 0, -12.0f).unison (B, 3, 0.36f, 0.8f, 0.25f)       // narrow: a bass holds up in mono
        .sub (SubShape::Sine, 0, 0.6f)
        .filter (0, FT::LP24, 420.0f, 0.2f, 0.3f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.18f, LfoMode::Free).mod (M::Lfo1, cut (0), oct (0.7f))
        .env (0, 0.004f, 0.6f, 1.0f, 0.18f)
        .mono (0.06f)
        .dist (DistType::SoftClip, 0.3f, 0.7f)
        .phaser (0.0f, 0.15f, 0.7f, 600.0f, 0.5f)
        .stereo (1.4f, 140.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.5f))
        .macro (1, "DETUNE").mod (M::Macro2, detuneOf (A), 0.3f).mod (M::Macro2, detuneOf (B), 0.3f)
        .macro (2, "PHASER").mod (M::Macro3, pid::PhaserMix, 0.5f)
        .tags ({ "dnb", "hip-hop", "trap", "dark", "deep", "detuned", "dry", "wavetable", "unison", "glide", "mono" });

    b.add ("Bass", "Acid Line", "A squelchy, resonant acid bass that slides between overlapping notes, for acid house and techno. Overlap notes to slide, hit hard for accents. M1 cutoff, M2 resonance, M3 decay, M4 saw to square.")
        .wave (A, "Basic Shapes", 0.5f).phase (A, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 260.0f, 0.72f, 0.35f, 0.3f)
        .env (0, 0.002f, 0.35f, 0.6f, 0.08f)
        .env (1, 0.001f, 0.22f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (3.6f))
        .mod (M::Velocity, cut (0), oct (1.5f))
        .mono (0.07f)
        .dist (DistType::Tube, 0.4f, 0.8f)
        .delay (EighthD, 0.3f, 0.14f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.2f)
        .macro (2, "DECAY").mod (M::Macro3, envP (1, EnvP::Decay), 0.25f)
        .macro (3, "SQUARE").mod (M::Macro4, pos (A), 0.25f)
        .tags ({ "techno", "house", "gritty", "punchy", "velocity", "wavetable", "glide", "mono" });

    b.add ("Bass", "Wobble Bass", "A tempo-locked wobble bass for dubstep and bass music: the classic wub. M1 doubles the wobble speed, M2 sets its depth, M3 drives it.")
        .wave (A, "Wobble", 0.2f).phase (A, 0.0f, 0.0f)
        .wave (B, "Basic Shapes", 0.5f, 0.6f).unison (B, 3, 0.25f, 0.7f, 0.3f)
        .sub (SubShape::Sine, 0, 0.7f, true)
        .filter (0, FT::LP24, 180.0f, 0.35f, 0.4f)
        .lfo (0, LfoShape::triangle(), Eighth, LfoMode::Trigger)
        .modUni (M::Lfo1, cut (0), oct (5.0f), M::Macro2).modUni (M::Lfo1, pos (A), 0.6f)
        .env (0, 0.003f, 0.5f, 1.0f, 0.12f)
        .mono (0.04f)
        .dist (DistType::Tube, 0.45f, 0.8f)
        .comp (-18.0f, 4.0f, 3.0f)
        .macro (0, "RATE").mod (M::Macro1, lfoRate (0), rateX2)
        .macro (1, "DEPTH", 0.8f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .tags ({ "dubstep", "gritty", "aggressive", "rhythmic", "dry", "wavetable", "unison", "mono" });

    b.add ("Bass", "Growl Machine", "A talking, growling dubstep bass: a moving mid-range snarl over a clean sub. The mod wheel and M1 move the growl, M2 adds bite, M3 squashes it.")
        .wave (A, "Growl", 0.3f).unison (A, 2, 0.12f)
        .wave (B, "Neuro", 0.25f, 0.6f).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.7f, true)
        .filter (0, FT::LP24, 2400.0f, 0.3f, 0.5f)
        .lfo (0, LfoShape::sawDown(), Eighth, LfoMode::Trigger).modUni (M::Lfo1, pos (A), 0.35f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .env (0, 0.003f, 0.5f, 1.0f, 0.1f)
        .mono (0.03f)
        .dist (DistType::Tube, 0.5f, 0.8f)
        .multiband (0.5f)
        .macro (0, "GROWL").mod (M::Macro1, pos (B), 0.6f)
        .macro (1, "BITE").mod (M::Macro2, cut (0), oct (1.5f)).mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "SQUASH").mod (M::Macro3, pid::MbDepth, 0.5f)
        .tags ({ "dnb", "dubstep", "gritty", "aggressive", "sub", "dry", "mod-wheel", "wavetable", "unison", "mono" });

    b.add ("Bass", "Neuro Stab", "A hard, aggressive digital bass with a moving notch, for neurofunk drum and bass and dubstep. M1 morphs the wavetable, M2 speeds up the notch, M3 drives it.")
        .wave (A, "Neuro", 0.1f).phase (A, 0.0f, 0.0f)
        .wave (B, "Neuro", 0.4f, 0.55f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.75f, true)
        .filter (0, FT::Notch, 900.0f, 0.5f).filter (1, FT::LP24, 5200.0f, 0.1f, 0.3f)
        .env (1, 0.001f, 0.3f, 0.0f, 0.2f).mod (M::Env2, pos (A), 0.55f)
        .lfo (0, LfoShape::triangle(), Quarter, LfoMode::Trigger).mod (M::Lfo1, cut (0), oct (2.0f))
        .env (0, 0.002f, 0.5f, 1.0f, 0.09f)
        .mono (0.03f)
        .dist (DistType::Tube, 0.5f, 0.9f)
        .multiband (0.6f)
        .macro (0, "MORPH").mod (M::Macro1, pos (B), 0.5f)
        .macro (1, "NOTCH RATE").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .tags ({ "dnb", "dubstep", "gritty", "digital", "aggressive", "dry", "wavetable", "mono" });

    b.add ("Bass", "FM Bass", "The classic rubbery, punchy FM bass for funk, synth-pop and electro. Play harder for more bite. M1 adds bite, M2 retunes the modulator.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).phase (B, 0.0f, 0.0f)                       // the modulator too, or the attack changes note to note
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.12f)
        .env (1, 0.001f, 0.28f, 0.1f, 0.2f).mod (M::Env2, xmodOf (A), 0.4f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .env (0, 0.002f, 0.8f, 0.5f, 0.12f)
        .mono (0.0f)
        .macro (0, "BITE").mod (M::Macro1, xmodOf (A), 0.3f)
        .macro (1, "RATIO").mod (M::Macro2, pitch (B), st (12.0f))
        .tags ({ "pop", "electro", "punchy", "digital", "dry", "velocity", "wavetable", "fm", "mono" });

    b.add ("Bass", "Rubber Band", "A round, bouncy, plucked square-wave bass with a short rubbery pop on each note. M1 opens the filter, M2 lengthens the pluck.")
        .wave (A, "Basic Shapes", 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Basic Shapes", 0.5f, 0.55f).tune (B, 0, 0, 7.0f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 150.0f, 0.3f, 0.2f, 0.4f)
        .env (1, 0.001f, 0.32f, 0.1f, 0.2f).mod (M::Env2, cut (0), oct (4.2f))
        .env (0, 0.002f, 0.7f, 0.6f, 0.12f)
        .mono (0.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "PLUCK").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .tags ({ "pop", "warm", "plucky", "punchy", "dry", "wavetable", "mono" });

    b.add ("Bass", "Fat Mini", "A fat, warm analog mono bass: three oscillators into a ladder filter, in the classic style. M1 cutoff, M2 emphasis, M3 filter drive.")
        .wave (A, "Analog Saw", 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Analog Saw", 0.85f, 0.75f).tune (B, 0, 0, 9.0f).phase (B, 0.0f, 0.0f)
        .wave (C, "Analog Square", 0.8f, 0.7f).tune (C, -1, 0, -6.0f).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 320.0f, 0.25f, 0.45f, 0.35f)
        .env (1, 0.002f, 0.45f, 0.25f, 0.25f).mod (M::Env2, cut (0), oct (3.0f))
        .env (0, 0.003f, 0.5f, 0.9f, 0.15f)
        .mono (0.04f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.5f))
        .macro (1, "EMPHASIS").mod (M::Macro2, reso (0), 0.35f)
        .macro (2, "DRIVE").mod (M::Macro3, driveOf (0), 0.5f)
        .tags ({ "synthwave", "electro", "warm", "punchy", "deep", "analog", "dry", "wavetable", "mono" });

    b.add ("Bass", "Boom Bass", "A deep, booming sub bass with a punchy pitch drop at the front, for trap and hip-hop low end. M1 sets how long it rings, M2 adds distortion.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .env (0, 0.001f, 1.4f, 0.0f, 0.3f).envShape (0, 0.0f, -0.3f, -0.45f)
        .env (1, 0.0005f, 0.07f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (18.0f))
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.35f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.15f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.5f)
        .tags ({ "hip-hop", "trap", "punchy", "deep", "sub", "dry", "wavetable", "mono" });

    b.add ("Bass", "Soul Pluck Bass", "A soft, round, plucked bass that mellows as each note rings, for R&B, soul and funk grooves. M1 brightens it.")
        .wave (A, "Pluck Decay", 0.6f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.6f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP12, 900.0f, 0.1f, 0.0f, 0.5f)
        .env (1, 0.001f, 0.25f, 0.2f, 0.2f).mod (M::Env2, cut (0), oct (2.0f)).mod (M::Env2, pos (A), -0.45f)
        .mod (M::Velocity, cut (0), oct (1.2f))
        .env (0, 0.002f, 0.9f, 0.55f, 0.14f)
        .voices (8)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .tags ({ "hip-hop", "r&b", "warm", "soft", "deep", "dry", "velocity", "wavetable" });

    b.add ("Bass", "Hollow Body", "A hollow, woody, rounded bass for deep house and UK garage. M1 changes how hollow it is, M2 opens the filter.")
        .wave (A, "Hollow Saw", 0.4f).phase (A, 0.0f, 0.0f)
        .wave (B, "Basic Shapes", 0.75f, 0.5f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP24, 500.0f, 0.2f, 0.15f, 0.4f)
        .env (1, 0.001f, 0.18f, 0.2f, 0.15f).mod (M::Env2, cut (0), oct (2.5f))
        .env (0, 0.002f, 0.3f, 0.75f, 0.1f)
        .mono (0.0f)
        .macro (0, "HOLLOW").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (3.0f))
        .tags ({ "house", "warm", "hollow", "deep", "dry", "wavetable", "mono" });

    b.add ("Bass", "Console Bass", "A buzzy chiptune pulse bass straight out of an old game console. M1 narrows the pulse, M2 crushes it.")
        .wave (A, "Pulse Width", 0.3f).phase (A, 0.0f, 0.0f)
        .lfoHz (0, LfoShape::triangle(), 0.8f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.1f)
        .env (0, 0.001f, 0.3f, 0.8f, 0.06f)
        .mono (0.0f, false)
        .dist (DistType::Bitcrush, 0.3f, 0.0f)
        .macro (0, "PULSE").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "CRUSH").mod (M::Macro2, pid::DistMix, 0.8f)
        .tags ({ "chiptune", "bright", "digital", "short", "dry", "wavetable", "mono" });

    b.add ("Bass", "Garage Donk", "A short, hollow FM bass with a woody knock on every note, bouncy enough for UK garage and bassline house. M1 makes the knock harder, M2 lengthens it.")
        .wave (A, "FM 2-1", 0.12f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.6f)
        .env (1, 0.001f, 0.14f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.4f)
        .env (0, 0.001f, 0.35f, 0.4f, 0.08f)
        .mono (0.0f)
        .comp (-16.0f, 3.0f, 2.0f)
        .macro (0, "KNOCK").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .tags ({ "house", "punchy", "hollow", "percussive", "short", "dry", "wavetable", "mono" });

    b.add ("Bass", "Dirt Saw", "An aggressive, gritty, folded saw bass for dubstep, riddim and heavy electro. M1 opens the filter, M2 folds harder, M3 squashes it.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 5, 0.3f, 0.8f, 0.25f)
        .sub (SubShape::Sine, 0, 0.65f, true)
        .filter (0, FT::LP24, 1200.0f, 0.2f, 0.4f, 0.3f)
        .env (1, 0.001f, 0.3f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (2.0f))
        .env (0, 0.002f, 0.5f, 1.0f, 0.1f)
        .mono (0.03f)
        .dist (DistType::Fold, 0.45f, 0.7f, 0.7f)
        .multiband (0.4f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "FOLD").mod (M::Macro2, pid::DistDrive, 0.45f)
        .macro (2, "SQUASH").mod (M::Macro3, pid::MbDepth, 0.5f)
        .tags ({ "dubstep", "electro", "gritty", "dirty", "aggressive", "dry", "wavetable", "unison", "mono" });

    b.add ("Bass", "Sync Bite", "A snarling hard-sync bass that bites at the start of each note, for electro and big-room drops. M1 raises the sync, M2 lengthens the snarl.")
        .wave (A, "Sync Saw", 0.1f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.65f)
        .filter (0, FT::LP12, 3200.0f, 0.1f, 0.2f, 0.3f)
        .env (1, 0.001f, 0.2f, 0.1f, 0.15f).mod (M::Env2, pos (A), 0.45f)
        .env (0, 0.002f, 0.4f, 0.9f, 0.1f)
        .mono (0.03f)
        .dist (DistType::SoftClip, 0.3f, 0.6f)
        .macro (0, "SYNC").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SNARL").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .tags ({ "electro", "gritty", "punchy", "aggressive", "dry", "wavetable", "mono" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "Super Lead", "A huge, wide supersaw lead for trance anthems, festival riffs and big chords. M1 filter, M2 detune, M3 delay, M4 reverb. Mod wheel adds vibrato.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 7, 0.32f, 0.75f, 1.0f)
        .wave (B, "Basic Shapes", 0.5f, 0.6f).tune (B, 1).unison (B, 5, 0.36f, 0.75f, 1.0f)
        .sub (SubShape::Triangle, 0, 0.4f)
        .filter (0, FT::LP12, 700.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.001f, 0.35f, 0.0f, 0.3f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.004f, 0.5f, 0.85f, 0.25f)
        .voices (8)
        .delay (EighthD, 0.32f, 0.2f).reverb (0.22f, 2.2f)
        .macro (0, "FILTER", 0.7f).mod (M::Macro1, cut (0), oct (5.0f))
        .macro (1, "DETUNE").mod (M::Macro2, detuneOf (A), 0.3f).mod (M::Macro2, detuneOf (B), 0.3f)
        .macro (2, "DELAY").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "REVERB").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .wheelVibrato()
        .tags ({ "trance", "pop", "bright", "wide", "detuned", "mod-wheel", "wavetable", "unison" });

    b.add ("Lead", "Mono Glide", "A warm, fat analog mono lead in the classic style, for gliding funk and synthwave lines. Overlap notes to slide; vibrato fades in on held notes. M1 cutoff, M2 resonance, M3 drive, M4 echo.")
        .wave (A, "Analog Saw", 0.9f)
        .wave (B, "Analog Square", 0.8f, 0.65f).tune (B, 0, 0, 8.0f)
        .filter (0, FT::LadderLP24, 1400.0f, 0.3f, 0.3f, 0.5f)
        .env (1, 0.002f, 0.5f, 0.35f, 0.3f).mod (M::Env2, cut (0), oct (2.2f))
        .env (0, 0.003f, 0.4f, 0.9f, 0.18f)
        .mono (0.09f)
        .delay (Eighth, 0.3f, 0.16f).reverb (0.14f, 1.6f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.35f)
        .macro (2, "DRIVE").mod (M::Macro3, driveOf (0), 0.5f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .autoVibrato (12.0f, 5.4f, 0.35f, 0.5f).wheelVibrato (30.0f, 5.8f)
        .tags ({ "synthwave", "warm", "analog", "smooth", "mod-wheel", "wavetable", "glide", "mono" });

    b.add ("Lead", "Sync Sweep", "A biting hard-sync lead that sweeps down as each note sounds, for electro and synthwave hooks. The mod wheel holds the sweep open. M1 sync, M2 sweep time, M3 drive, M4 echo.")
        .wave (A, "Sync Saw", 0.12f).unison (A, 2, 0.1f)
        .env (1, 0.001f, 0.7f, 0.25f, 0.3f).envShape (1, 0.0f, -0.3f, -0.45f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::ModWheel, pos (A), 0.35f)
        .filter (0, FT::LP12, 9000.0f, 0.1f, 0.2f, 0.3f)
        .env (0, 0.002f, 0.4f, 0.9f, 0.15f)
        .mono (0.05f)
        .dist (DistType::Tube, 0.3f, 0.5f).delay (EighthD, 0.3f, 0.18f).reverb (0.12f, 1.5f)
        .macro (0, "SYNC").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "SWEEP").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "synthwave", "electro", "bright", "aggressive", "mod-wheel", "wavetable", "unison", "mono" });

    b.add ("Lead", "Screamer", "A screaming, overdriven, resonant lead for heavy riffs and dirty solos. The mod wheel opens the filter. M1 cutoff, M2 scream, M3 dirt, M4 echo.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 3, 0.2f)
        .wave (B, "Basic Shapes", 0.75f, 0.5f).tune (B, -1)
        .filter (0, FT::LadderLP24, 900.0f, 0.62f, 0.7f, 0.6f)
        .env (1, 0.004f, 0.9f, 0.5f, 0.3f).mod (M::Env2, cut (0), oct (2.4f))
        .mod (M::ModWheel, cut (0), oct (1.8f))
        .env (0, 0.003f, 0.4f, 0.9f, 0.2f)
        .mono (0.07f)
        .dist (DistType::Tube, 0.55f, 0.85f, 0.7f).delay (Quarter, 0.35f, 0.2f).reverb (0.15f, 2.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SCREAM").mod (M::Macro2, reso (0), 0.25f)
        .macro (2, "DIRT").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .autoVibrato (14.0f, 5.8f, 0.4f, 0.4f)
        .tags ({ "electro", "gritty", "dirty", "aggressive", "mod-wheel", "wavetable", "unison", "glide", "mono" });

    b.add ("Lead", "Whistler", "A breathy, airy whistle that always glides between notes, for lonesome melodies. M1 adds breath, M2 adds space.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f).tune (A, 1).toFilter2 (A)
        .noise (NoiseType::Pink, 0.2f, 0.4f)
        .filter (0, FT::BP12, 1800.0f, 0.35f, 0.0f, 1.0f)
        .env (0, 0.06f, 0.3f, 0.9f, 0.25f)
        .mono (0.12f, true, false)
        .delay (Quarter, 0.25f, 0.12f).reverb (0.3f, 2.8f)
        .macro (0, "BREATH").mod (M::Macro1, pid::NoiseLevel, 0.4f)
        .macro (1, "SPACE").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .autoVibrato (18.0f, 5.2f, 0.25f, 0.6f).wheelVibrato (35.0f, 5.5f)
        .tags ({ "downtempo", "airy", "soft", "smooth", "mod-wheel", "wavetable", "glide", "mono" });

    b.add ("Lead", "Rave Drive", "A loud, buzzing 90s rave lead: wide pulse-width stacks that scoop up into each note. M1 width, M2 chorus, M3 drive.")
        .wave (A, "Pulse Width", 0.35f).unison (A, 5, 0.5f, 0.8f, 1.0f)
        .wave (B, "Basic Shapes", 0.5f, 0.7f).tune (B, -1).unison (B, 3, 0.45f, 0.7f, 0.3f)
        .wave (C, "Basic Shapes", 0.5f, 0.5f).tune (C, 1).unison (C, 3, 0.4f)
        .lfoHz (0, LfoShape::triangle(), 3.2f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.25f)
        .env (1, 0.001f, 0.12f, 0.0f, 0.2f)
        .mod (M::Env2, pitch (A), -st (5.0f)).mod (M::Env2, pitch (B), -st (5.0f)).mod (M::Env2, pitch (C), -st (5.0f))
        .filter (0, FT::LP12, 7500.0f, 0.15f, 0.3f)
        .env (0, 0.005f, 0.4f, 0.9f, 0.2f)
        .mono (0.08f, true, false)
        .dist (DistType::SoftClip, 0.35f, 0.6f).chorus (0.5f, 0.8f, 0.6f).reverb (0.2f, 1.8f)
        .macro (0, "WIDTH").mod (M::Macro1, detuneOf (A), 0.3f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusDepth, 0.4f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "electro", "bright", "wide", "vintage", "aggressive", "wavetable", "unison", "glide", "mono" });

    b.add ("Lead", "Chip Lead", "A bright, beepy chiptune pulse lead straight from an old game console. M1 changes the pulse width, M2 adds an octave trill, M3 crushes it. Mod wheel adds vibrato.")
        .wave (A, "Pulse Width", 0.53f).phase (A, 0.0f, 0.0f)
        .env (0, 0.001f, 0.2f, 0.8f, 0.05f)
        .mono (0.0f, false)
        .lfoHz (0, LfoShape::square(), 14.0f, LfoMode::Trigger).modUni (M::Lfo1, pitch (A), st (12.0f), M::Macro2)
        .dist (DistType::Bitcrush, 0.25f, 0.0f)
        .delay (Eighth, 0.25f, 0.15f)
        .macro (0, "PULSE").mod (M::Macro1, pos (A), -0.45f)
        .macro (1, "TRILL")
        .macro (2, "CRUSH").mod (M::Macro3, pid::DistMix, 0.8f)
        .wheelVibrato (30.0f, 6.5f)
        .tags ({ "chiptune", "bright", "thin", "digital", "mod-wheel", "wavetable", "mono" });

    b.add ("Lead", "Glass Lead", "A bright, bell-like digital lead with a long tail, glassy and clean for melodies. M1 brightens it, M2 echo, M3 space.")
        .wave (A, "FM 3-1", 0.22f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, 1)
        .env (1, 0.001f, 0.6f, 0.2f, 0.4f).mod (M::Env2, pos (A), 0.25f)
        .filter (0, FT::LP12, 8000.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.002f, 0.8f, 0.7f, 0.4f)
        .voices (6)
        .chorus (0.35f).delay (EighthD, 0.35f, 0.22f).reverb (0.25f, 2.6f)
        .macro (0, "BRIGHT").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .wheelVibrato()
        .tags ({ "pop", "bright", "glassy", "digital", "long", "mod-wheel", "wavetable" });

    b.add ("Lead", "Talk Lead", "A talking vowel lead in the talk-box style, for funk, G-funk and R&B hooks; the mod wheel takes over the mouth. M1 vowel, M2 talk speed, M3 drive.")
        .wave (A, "Talk Box", 0.3f).unison (A, 2, 0.12f)
        .lfo (0, LfoShape::sine(), Half, LfoMode::Trigger).mod (M::Lfo1, pos (A), 0.25f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .filter (0, FT::LP12, 6000.0f, 0.1f, 0.2f, 0.3f)
        .env (0, 0.004f, 0.4f, 0.9f, 0.15f)
        .mono (0.08f)
        .dist (DistType::Tube, 0.3f, 0.5f).delay (Eighth, 0.28f, 0.15f).reverb (0.14f, 1.6f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "TALK RATE").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "hip-hop", "r&b", "bright", "vintage", "mod-wheel", "wavetable", "unison", "glide", "mono" });

    b.add ("Lead", "Soft Pulse", "A mellow, rounded square lead, soft enough for melodies and chords alike. M1 cutoff, M2 chorus, M3 echo, M4 space.")
        .wave (A, "Analog Square", 0.6f)
        .wave (B, "Basic Shapes", 0.25f, 0.5f).tune (B, 1, 0, 5.0f)
        .filter (0, FT::LP24, 1800.0f, 0.18f, 0.0f, 0.5f)
        .env (1, 0.01f, 0.6f, 0.4f, 0.4f).mod (M::Env2, cut (0), oct (1.5f))
        .env (0, 0.012f, 0.5f, 0.85f, 0.3f)
        .voices (8)
        .chorus (0.3f, 0.5f, 0.5f).delay (Quarter, 0.3f, 0.16f).reverb (0.22f, 2.2f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusMix, 0.4f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .wheelVibrato()
        .tags ({ "synthwave", "pop", "warm", "soft", "smooth", "mod-wheel", "wavetable" });

    b.add ("Lead", "Fifth Stack", "A big, bold lead of saws stacked a fifth apart, for single-finger riffs in house, rave and trance. M1 cutoff, M2 drive, M3 echo.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 3, 0.22f)
        .wave (B, "Basic Shapes", 0.5f, 0.7f).tune (B, 0, 7).unison (B, 3, 0.22f)
        .sub (SubShape::Square, -1, 0.45f)
        .filter (0, FT::LP24, 1100.0f, 0.22f, 0.3f, 0.4f)
        .env (1, 0.001f, 0.4f, 0.3f, 0.3f).mod (M::Env2, cut (0), oct (2.6f))
        .env (0, 0.003f, 0.4f, 0.9f, 0.15f)
        .mono (0.04f)
        .dist (DistType::SoftClip, 0.3f, 0.6f).delay (EighthD, 0.3f, 0.16f).reverb (0.14f, 1.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .wheelVibrato()
        .tags ({ "house", "trance", "bright", "wide", "mod-wheel", "wavetable", "unison", "mono" });

    b.add ("Lead", "Sci-Fi Glide", "An eerie, pure, singing tone that slides between every note, like an old sci-fi soundtrack. Bend range is an octave. M1 tone, M2 space.")
        .wave (A, "Basic Shapes", 0.08f).phase (A, 0.0f, 0.0f)
        .env (0, 0.08f, 0.3f, 1.0f, 0.3f)
        .mono (0.22f, true, false)
        .bend (12)
        .reverb (0.35f, 3.2f)
        .macro (0, "TONE").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "SPACE").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .autoVibrato (25.0f, 5.6f, 0.15f, 0.5f).wheelVibrato (30.0f, 6.0f)
        .tags ({ "cinematic", "smooth", "eerie", "mod-wheel", "wavetable", "glide", "mono" });

    b.add ("Lead", "Shredder", "A high-gain, screaming, distorted lead for rock-style solos and big riffs. M1 gain, M2 tone, M3 echo. Mod wheel adds wide vibrato.")
        .wave (A, "Resonant Saw", 0.62f)
        .wave (B, "Basic Shapes", 0.5f, 0.6f).tune (B, 0, 0, -9.0f)
        .filter (0, FT::LP24, 2600.0f, 0.2f, 0.5f, 0.5f)
        .env (0, 0.003f, 0.5f, 0.9f, 0.2f)
        .mono (0.05f)
        .dist (DistType::Tube, 0.6f, 1.0f, 0.55f).fxFilter (FT::LP12, 3200.0f, 0.1f)
        .delay (Quarter, 0.32f, 0.18f).reverb (0.15f, 1.8f)
        .macro (0, "GAIN").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "TONE").mod (M::Macro2, pid::FxfCutoff, oct (1.5f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .autoVibrato (10.0f, 5.6f, 0.5f, 0.5f).wheelVibrato (40.0f, 6.0f)
        .tags ({ "gritty", "dirty", "aggressive", "mod-wheel", "wavetable", "mono" });

    // =========================================================================================
    // Pluck
    // =========================================================================================
    b.add ("Pluck", "Classic Pluck", "The all-purpose synth pluck, clean and bright for house, pop and trance riffs. Play harder for a brighter attack. M1 cutoff, M2 decay, M3 echo, M4 space.")
        .wave (A, "Basic Shapes", 0.5f)
        .wave (B, "Basic Shapes", 0.75f, 0.55f).tune (B, 0, 0, 6.0f)
        .filter (0, FT::LP24, 320.0f, 0.2f, 0.0f, 0.5f)
        .env (1, 0.001f, 0.28f, 0.0f, 0.28f).mod (M::Env2, cut (0), oct (5.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.6f, 0.0f, 0.4f)
        .delay (EighthD, 0.35f, 0.22f).reverb (0.2f, 1.8f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f).mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "house", "pop", "clean", "plucky", "velocity", "wavetable" });

    b.add ("Pluck", "Trance Pluck", "The classic trance pluck: wide, bright unison saws with a short pluck and a long echo tail. M1 cutoff, M2 decay, M3 echo, M4 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 5, 0.3f, 0.75f, 1.0f)
        .wave (B, "Basic Shapes", 0.5f, 0.6f).tune (B, 1).unison (B, 3, 0.3f)
        .filter (0, FT::LP24, 380.0f, 0.18f, 0.0f, 0.5f)
        .env (1, 0.001f, 0.22f, 0.05f, 0.3f).mod (M::Env2, cut (0), oct (5.5f))
        .env (0, 0.001f, 0.5f, 0.25f, 0.45f)
        .delay (EighthD, 0.42f, 0.28f).reverb (0.28f, 2.6f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "bright", "wide", "plucky", "wavetable", "unison" });

    b.add ("Pluck", "Fading Partials", "A soft, natural pluck whose overtones fade away one after another, for gentle melodies. M1 damps it, M2 chorus, M3 space.")
        .wave (A, "Pluck Decay", 0.85f).phase (A, 0.0f, 0.0f)
        .env (1, 0.0f, 0.9f, 0.0f, 0.5f).envShape (1, 0.0f, -0.5f, -0.45f).mod (M::Env2, pos (A), -0.85f)
        .env (0, 0.001f, 1.6f, 0.0f, 0.5f)
        .voices (12)
        .chorus (0.25f).reverb (0.22f, 2.0f)
        .macro (0, "DAMP").mod (M::Macro1, envP (1, EnvP::Decay), -0.2f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusMix, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "warm", "plucky", "soft", "organic", "wavetable" });

    b.add ("Pluck", "Kalimba Dream", "A sampled kalimba with a soft sine an octave above and a wash of echo, warm and dreamy for lo-fi and R&B. M1 adds the octave, M2 echo, M3 space.")
        .sample (A, "Kalimba")
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 1)
        .env (0, 0.001f, 1.2f, 0.0f, 0.6f)
        .delay (EighthD, 0.4f, 0.25f).reverb (0.3f, 3.0f)
        .macro (0, "OCTAVE").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "lo-fi", "r&b", "warm", "plucky", "organic", "dreamy", "wavetable", "sample" });

    b.add ("Pluck", "Glass Pluck", "A delicate struck-glass pluck with a shimmering tail that breaks into grains an octave up. M1 changes the glass, M2 echo, M3 space.")
        .wave (A, "Glass", 0.35f)
        .sample (B, "Glass Hit", 0.6f)
        .env (1, 0.001f, 0.5f, 0.0f, 0.4f).mod (M::Env2, pos (A), 0.4f)
        .env (0, 0.001f, 1.4f, 0.0f, 0.8f)
        .chorus (0.3f).grains (300.0f, 70.0f, 14.0f, 12.0f, 0.5f, 0.35f, 0.2f).delay (Quarter, 0.35f, 0.2f).reverb (0.32f, 3.2f)
        .macro (0, "GLASS").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f).mod (M::Macro2, pid::GrainMix, 0.25f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "pop", "bright", "plucky", "glassy", "wavetable", "sample" });

    b.add ("Pluck", "Sync Pluck", "A zippy hard-sync pluck with a vocal, biting attack. M1 sync depth, M2 decay, M3 echo.")
        .wave (A, "Sync Saw", 0.05f).unison (A, 3, 0.18f)
        .env (1, 0.001f, 0.25f, 0.0f, 0.25f).mod (M::Env2, pos (A), 0.55f).mod (M::Env2, cut (0), oct (2.0f))
        .filter (0, FT::LP12, 2400.0f, 0.15f, 0.1f, 0.5f)
        .env (0, 0.001f, 0.45f, 0.0f, 0.35f)
        .delay (EighthD, 0.35f, 0.2f).reverb (0.18f, 1.8f)
        .macro (0, "SYNC").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .tags ({ "electro", "bright", "plucky", "digital", "wavetable", "unison" });

    b.add ("Pluck", "Digi Pluck", "A glassy, bright digital FM pluck for pop, future bass and R&B melodies. Play harder for more edge. M1 edge, M2 decay, M3 echo, M4 space.")
        .wave (A, "Sine")
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7)
        .wave (C, "Sine", 0.0f, 0.4f).tune (C, 1)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .env (1, 0.001f, 0.18f, 0.0f, 0.2f).mod (M::Env2, xmodOf (A), 0.45f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .env (0, 0.001f, 0.7f, 0.0f, 0.4f)
        .chorus (0.3f).delay (EighthD, 0.38f, 0.24f).reverb (0.24f, 2.4f)
        .macro (0, "EDGE").mod (M::Macro1, xmodOf (A), 0.25f)
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "pop", "r&b", "bright", "plucky", "glassy", "digital", "velocity", "wavetable", "fm" });

    b.add ("Pluck", "Bossa Pluck", "A soft, sampled plucked-string tone, warm and intimate for bossa, lo-fi and acoustic-feeling melodies. Play harder for a brighter pick. M1 tone, M2 room. Mod wheel adds vibrato.")
        .sample (A, "Plucked String")
        .filter (0, FT::LP12, 2600.0f, 0.1f, 0.0f, 0.6f)
        .mod (M::Velocity, cut (0), oct (1.8f))
        .env (0, 0.001f, 2.5f, 0.0f, 0.5f)
        .reverb (0.2f, 1.6f, 0.4f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .wheelVibrato (18.0f, 5.5f)
        .tags ({ "lo-fi", "warm", "plucky", "soft", "organic", "velocity", "mod-wheel", "sample" });

    b.add ("Pluck", "Soft Wood Pluck", "A warm sampled marimba with a soft triangle underneath, round and woody for tropical house and gentle patterns. M1 tone, M2 tremolo, M3 room.")
        .sample (A, "Marimba")
        .wave (B, "Basic Shapes", 0.25f, 0.5f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.5f))
        .env (0, 0.001f, 0.9f, 0.0f, 0.5f)
        .lfoHz (0, LfoShape::sine(), 4.5f, LfoMode::Free).modUni (M::Lfo1, pid::AmpLevel, -0.35f, M::Macro2)
        .reverb (0.26f, 2.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "TREMOLO")
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "house", "warm", "plucky", "organic", "percussive", "velocity", "wavetable", "sample" });

    b.add ("Pluck", "Bit Pluck", "A crunchy, low-resolution 8-bit pluck that cleans up as it rings. M1 keeps it crushed, M2 echo.")
        .wave (A, "Bit Crush", 0.1f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.2f, 0.0f, 0.2f).mod (M::Env2, pos (A), 0.7f)
        .env (0, 0.001f, 0.35f, 0.0f, 0.25f)
        .delay (Sixteenth, 0.45f, 0.3f).reverb (0.15f, 1.2f)
        .macro (0, "CRUSH").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayFb, 0.3f)
        .tags ({ "chiptune", "gritty", "plucky", "digital", "short", "wavetable" });

    b.add ("Pluck", "Comb Pluck", "A woody, organic pluck from a burst of noise ringing in a tuned comb filter, the way physical models pluck. M1 damps it, M2 colours the burst, M3 room.")
        .off (A)
        .noise (NoiseType::White, 0.0f, -0.3f, false, 0.0f)                         // one burst for both sides, so the string is not two strings
        .env (1, 0.0f, 0.012f, 0.0f, 0.012f).envShape (1, 0.0f, 0.0f, 0.0f).modUni (M::Env2, pid::NoiseLevel, 1.0f)
        .filter (0, FT::CombPlus, 261.63f, 0.992f, 0.0f, 1.0f).morph (0, 0.12f)
        .filter (1, FT::LP12, 6000.0f, 0.05f, 0.1f, 0.5f).gain (1, 12.0f)         // a short burst barely fills the comb
        .mod (M::Velocity, morphOf (0), -0.1f)
        .env (0, 0.0005f, 6.0f, 0.0f, 0.6f).envShape (0, 0.0f, -0.2f, -0.45f)
        .voices (10)
        .reverb (0.18f, 1.8f)
        .macro (0, "DAMP").mod (M::Macro1, morphOf (0), 0.5f)
        .macro (1, "BURST").mod (M::Macro2, pid::NoiseColor, -0.7f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "plucky", "organic", "short", "velocity" });

    // =========================================================================================
    // Keys
    // =========================================================================================
    b.add ("Chords", "Barking Chords", "Warm, round, mellow chords that bark when you dig in, with a slow stereo tremolo, for neo-soul, R&B and lo-fi. M1 bark, M2 tremolo, M3 chorus, M4 room.")
        .wave (A, "Electric Piano", 0.25f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.5f, 0.0f, 0.3f).mod (M::Env2, pos (A), 0.3f)
        .mod (M::Velocity, pos (A), 0.3f)
        .env (0, 0.001f, 2.8f, 0.0f, 0.35f).envShape (0, 0.0f, -0.35f, -0.45f)
        .velocity (0.7f)
        .tremoloHz (4.2f, 0.0f, 0.15f, 1.0f)                        // the two sides in turn: a stereo tremolo
        .chorus (0.0f, 0.5f, 0.4f).reverb (0.16f, 1.6f)
        .macro (0, "BARK").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "TREMOLO", 0.4f).mod (M::Macro2, pid::TremDepth, 1.0f)
        .macro (2, "CHORUS", 0.5f).mod (M::Macro3, pid::ChorusMix, 0.6f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "hip-hop", "lo-fi", "r&b", "warm", "vintage", "velocity", "wavetable" });

    b.add ("Chords", "Glassy FM", "Glassy, shiny eighties FM chords that open each chord with a bright sparkle, for synth-pop, city pop and R&B ballads. Play harder for more shine. M1 shine, M2 chorus, M3 room.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 3, 9, 69.0f).phase (B, 0.0f, 0.0f)
        .wave (C, "FM 1-1", 0.1f, 0.6f).phase (C, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.02f)
        .env (1, 0.001f, 0.12f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.16f)
        .mod (M::Velocity, xmodOf (A), 0.12f).mod (M::Velocity, pos (C), 0.12f)
        .env (0, 0.001f, 3.0f, 0.0f, 0.4f)
        .velocity (0.65f)
        .chorus (0.35f, 0.45f, 0.4f).reverb (0.18f, 1.8f)
        .macro (0, "SHINE").mod (M::Macro1, xmodOf (A), 0.15f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusMix, 0.4f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "synthwave", "pop", "r&b", "bright", "glassy", "digital", "velocity", "wavetable", "fm" });

    b.add ("Chords", "Spinning Chords", "Steady, buzzing gospel-style chords with a percussive click, through a rotating speaker turning slowly (switch the Rotary's SPEED to Fast for the quick spin), for soul, funk and R&B. M1 swirl, M2 adds upper harmonics, M3 click, M4 drive.")
        .wave (A, "Organ", 0.4f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7)
        .env (1, 0.0f, 0.18f, 0.0f, 0.1f).modUni (M::Env2, level (B), 0.7f, M::Macro3)
        .env (0, 0.003f, 0.1f, 1.0f, 0.05f)
        .velocity (0.0f)
        .dist (DistType::Tube, 0.15f, 0.5f).rotary (RotSpeed::Slow, 0.55f, 0.5f, 0.1f, 1.2f).reverb (0.14f, 1.4f)
        .macro (0, "SWIRL").mod (M::Macro1, pid::RotDepth, 0.4f)
        .macro (1, "UPPER").mod (M::Macro2, pos (A), 0.5f)
        .macro (2, "CLICK", 0.6f)
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.5f).mod (M::Macro4, pid::RotDrive, 0.4f)
        .tags ({ "hip-hop", "r&b", "warm", "vintage", "wavetable" });

    b.add ("Pluck", "Funk Quack", "A funky, nasal, quacking pulse through a band-pass, for funk riffs and comping. Play harder for more quack. M1 wah, M2 phaser, M3 mute.")
        .wave (A, "Pulse Width", 0.7f).phase (A, 0.0f, 0.0f)
        .filter (0, FT::BP12, 900.0f, 0.3f, 0.3f, 0.7f)
        .env (1, 0.001f, 0.25f, 0.1f, 0.1f).mod (M::Env2, cut (0), oct (2.2f))
        .mod (M::Velocity, cut (0), oct (1.2f))
        .env (0, 0.001f, 1.2f, 0.0f, 0.07f)
        .velocity (0.6f)
        .dist (DistType::Tube, 0.25f, 0.5f).phaser (0.0f, 0.5f, 0.7f, 900.0f, 0.5f)
        .macro (0, "WAH").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "PHASER").mod (M::Macro2, pid::PhaserMix, 0.5f)
        .macro (2, "MUTE").mod (M::Macro3, envP (0, EnvP::Decay), -0.25f)
        .tags ({ "bright", "plucky", "rhythmic", "short", "dry", "velocity", "wavetable" });

    b.add ("Keys", "Music Box", "A small, sweet wind-up music box with a gentle echo, nostalgic for intros and lullaby melodies. M1 echo, M2 space.")
        .sample (A, "Music Box")
        .env (0, 0.001f, 3.0f, 0.0f, 0.8f)
        .delay (Eighth, 0.3f, 0.15f).reverb (0.3f, 2.8f)
        .macro (0, "ECHO").mod (M::Macro1, pid::DelayMix, 0.3f)
        .macro (1, "SPACE").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .tags ({ "lo-fi", "soft", "vintage", "dreamy", "sample" });

    b.add ("Chords", "Driven Tremolo", "Nasal, gritty, overdriven chords with a fast tremolo, for dirty soul, funk and blues-rock. Play harder for more bite. M1 tremolo depth, M2 bite, M3 drive, M4 room.")
        .wave (A, "Reed", 0.35f).phase (A, 0.0f, 0.0f)
        .wave (B, "Electric Piano", 0.3f, 0.6f).phase (B, 0.0f, 0.0f)
        .env (1, 0.001f, 0.35f, 0.0f, 0.2f).mod (M::Env2, pos (B), 0.35f)
        .mod (M::Velocity, pos (B), 0.25f)
        .filter (0, FT::LP12, 2800.0f, 0.1f, 0.2f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.3f))
        .env (0, 0.001f, 2.0f, 0.0f, 0.25f)
        .velocity (0.65f)
        .lfoHz (0, LfoShape::sine(), 5.6f, LfoMode::Free).modUni (M::Lfo1, pid::AmpLevel, -0.45f, M::Macro1)
        .dist (DistType::Tube, 0.3f, 0.6f).reverb (0.14f, 1.4f)
        .macro (0, "TREMOLO", 0.5f)
        .macro (1, "BITE").mod (M::Macro2, pos (A), 0.5f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "hip-hop", "gritty", "dirty", "vintage", "velocity", "wavetable" });

    b.add ("Chords", "Digital Glint", "Bright, glassy digital chords with a sharp ping on the attack, for eighties pop and future funk. M1 ping, M2 chorus, M3 space.")
        .wave (A, "FM 1-1", 0.08f)
        .wave (B, "Glass", 0.3f, 0.0f).tune (B, 1)
        .env (1, 0.001f, 0.4f, 0.0f, 0.3f).mod (M::Env2, pos (A), 0.2f)
        .mod (M::Velocity, pos (A), 0.2f)
        .env (2, 0.001f, 0.5f, 0.0f, 0.4f).modUni (M::Env3, level (B), 0.5f)
        .env (0, 0.001f, 2.5f, 0.2f, 0.5f)
        .velocity (0.65f)
        .chorus (0.45f, 0.4f, 0.5f).reverb (0.22f, 2.2f)
        .macro (0, "PING").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusDepth, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "synthwave", "pop", "bright", "glassy", "digital", "velocity", "wavetable" });

    b.add ("Chords", "Dream Chords", "Soft, warm, dreamy struck chords with a pad swelling in underneath held notes, for lo-fi, R&B and ballads. M1 pad level, M2 echo, M3 space.")
        .sample (A, "Felt Piano")
        .sample (B, "Warm Pad", 0.0f)
        .env (1, 1.5f, 1.0f, 1.0f, 1.5f).modUni (M::Env2, level (B), 0.55f)
        .env (0, 0.001f, 4.0f, 0.6f, 1.5f)
        .chorus (0.3f).delay (Quarter, 0.3f, 0.15f).reverb (0.35f, 4.0f, 0.75f)
        .macro (0, "PAD").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "hip-hop", "lo-fi", "r&b", "warm", "soft", "dreamy", "sample" });

    b.add ("Pluck", "Brittle Pluck", "A bright, brittle, glassy pluck with a thin pulse an octave up that ignores how hard you play. M1 brings up the octave, M2 room.")
        .wave (A, "Pluck Decay", 0.5f).phase (A, 0.0f, 0.0f)
        .wave (B, "Pulse Width", 0.85f, 0.4f).tune (B, 1)
        .env (1, 0.0f, 1.2f, 0.0f, 0.3f).mod (M::Env2, pos (A), -0.45f)
        .filter (0, FT::HP12, 180.0f, 0.1f)
        .env (0, 0.001f, 1.8f, 0.0f, 0.12f)
        .velocity (0.1f)
        .reverb (0.2f, 1.8f)
        .macro (0, "OCTAVE").mod (M::Macro1, level (B), 0.4f)
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .tags ({ "pop", "bright", "plucky", "thin", "wavetable" });

    b.add ("Chords", "House Knock", "Classic house chord stabs: a hollow, percussive tone with a quick knock on every chord, for 90s house and garage. M1 knock, M2 more harmonics, M3 room.")
        .wave (A, "Organ", 0.3f).phase (A, 0.0f, 0.0f)
        .wave (B, "FM 2-1", 0.15f, 0.5f).phase (B, 0.0f, 0.0f)
        .env (1, 0.001f, 0.12f, 0.0f, 0.1f).mod (M::Env2, pos (B), 0.3f)
        .filter (0, FT::LP12, 3500.0f, 0.1f, 0.15f, 0.3f)
        .env (0, 0.001f, 0.4f, 0.75f, 0.06f)
        .velocity (0.25f)
        .comp (-16.0f, 4.0f, 2.0f).reverb (0.12f, 1.0f, 0.35f)
        .macro (0, "KNOCK").mod (M::Macro1, pos (B), 0.3f)
        .macro (1, "HARMONICS").mod (M::Macro2, pos (A), 0.5f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "house", "punchy", "hollow", "vintage", "percussive", "wavetable" });

    // =========================================================================================
    // Brass
    // =========================================================================================
    b.add ("Chords", "Poly Punch", "Punchy analog polysynth chord stabs whose filter snaps open on every chord, for synth-pop and synthwave. Aftertouch and velocity brighten it. M1 bright, M2 slower attack, M3 chorus, M4 room.")
        .wave (A, "Analog Saw", 0.95f)
        .wave (B, "Analog Saw", 0.95f, 0.75f).tune (B, 0, 0, 9.0f)
        .filter (0, FT::LP24, 420.0f, 0.12f, 0.15f, 0.45f)
        .env (1, 0.07f, 0.6f, 0.55f, 0.3f).mod (M::Env2, cut (0), oct (3.2f))
        .mod (M::Velocity, cut (0), oct (0.8f)).mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.03f, 0.4f, 0.9f, 0.22f)
        .chorus (0.25f, 0.5f, 0.4f).reverb (0.16f, 1.6f)
        .macro (0, "BRIGHT").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "ATTACK").mod (M::Macro2, envP (1, EnvP::Attack), 0.15f).mod (M::Macro2, envP (0, EnvP::Attack), 0.12f)
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusMix, 0.4f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .wheelVibrato (18.0f, 5.4f)
        .tags ({ "synthwave", "pop", "punchy", "analog", "velocity", "mod-wheel", "aftertouch", "wavetable" });

    b.add ("Brass", "Brass Section", "A bold, bright sampled brass section for stabs and fanfares, reinforced with a brass wavetable. Play harder for more blare. M1 bright, M2 room.")
        .sample (A, "Brass Ensemble")
        .wave (B, "Brass", 0.45f, 0.55f).unison (B, 2, 0.15f)
        .filter (0, FT::LP12, 1500.0f, 0.1f, 0.0f, 0.4f)
        .env (1, 0.06f, 0.5f, 0.5f, 0.3f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.04f, 0.4f, 0.9f, 0.25f)
        .reverb (0.2f, 1.9f)
        .macro (0, "BRIGHT").mod (M::Macro1, cut (0), oct (2.0f)).mod (M::Macro1, pos (B), 0.3f)
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .wheelVibrato (16.0f, 5.2f)
        .tags ({ "cinematic", "pop", "bright", "punchy", "velocity", "mod-wheel", "wavetable", "sample", "unison" });

    b.add ("Pad", "Warm Distance", "A warm, distant, mellow pad with a slow breathy attack and a late vibrato, soft enough to sit under vocals. M1 bright, M2 hall.")
        .wave (A, "Brass", 0.18f)
        .wave (B, "Flute", 0.4f, 0.4f)
        .filter (0, FT::LP12, 900.0f, 0.08f, 0.0f, 0.5f)
        .env (1, 0.25f, 0.8f, 0.6f, 0.4f).mod (M::Env2, cut (0), oct (1.4f)).mod (M::Env2, pos (A), 0.2f)
        .env (0, 0.12f, 0.5f, 0.9f, 0.4f)
        .reverb (0.3f, 2.8f, 0.7f)
        .macro (0, "BRIGHT").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "HALL").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .autoVibrato (7.0f, 4.8f, 0.6f, 0.8f)
        .tags ({ "downtempo", "warm", "dark", "soft", "wavetable" });

    b.add ("Chords", "Power Stab", "A short, punchy, wide chord stab of unison saws snapping open, for big-room, trance and EDM drops. M1 bright, M2 longer, M3 room.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 4, 0.25f)
        .wave (B, "Brass", 0.7f, 0.7f)
        .filter (0, FT::LP24, 500.0f, 0.15f, 0.3f, 0.4f)
        .env (1, 0.005f, 0.22f, 0.15f, 0.2f).mod (M::Env2, cut (0), oct (4.0f))
        .env (0, 0.002f, 0.35f, 0.5f, 0.15f)
        .comp (-18.0f, 4.0f, 3.0f).reverb (0.18f, 1.2f, 0.4f)
        .macro (0, "BRIGHT").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "house", "trance", "wide", "punchy", "short", "wavetable", "unison" });

    b.add ("Chords", "Regal Chords", "Bright, buzzing, regal chords whose tone opens with each note, for fanfares, anthems and big intros. Play harder for more brilliance. M1 brilliance, M2 hall.")
        .wave (A, "Brass", 0.3f).unison (A, 2, 0.14f)
        .wave (B, "Brass", 0.3f, 0.6f).tune (B, -1)
        .env (1, 0.05f, 0.4f, 0.6f, 0.25f).mod (M::Env2, pos (A), 0.45f).mod (M::Env2, pos (B), 0.35f)
        .mod (M::Velocity, pos (A), 0.2f)
        .env (0, 0.03f, 0.3f, 0.95f, 0.2f)
        .reverb (0.26f, 2.4f, 0.7f)
        .macro (0, "BRILLIANCE").mod (M::Macro1, pos (A), 0.25f).mod (M::Macro1, pos (B), 0.25f)
        .macro (1, "HALL").mod (M::Macro2, pid::ReverbMix, 0.4f)
        .wheelVibrato (16.0f, 5.2f)
        .tags ({ "cinematic", "pop", "bright", "wide", "velocity", "mod-wheel", "wavetable", "unison" });

    b.add ("Pad", "Growing Wall", "A swelling saw pad that grows from silence into a huge wall as the filter opens, for builds and intros. Hold the chord. M1 swell time, M2 bright, M3 hall.")
        .wave (A, "Analog Saw", 0.9f).unison (A, 3, 0.2f)
        .wave (B, "Brass", 0.4f, 0.6f)
        .filter (0, FT::LP24, 260.0f, 0.1f, 0.2f, 0.4f)
        .env (1, 1.4f, 0.8f, 0.8f, 0.6f).envShape (1, 0.3f, -0.45f, -0.45f).mod (M::Env2, cut (0), oct (4.2f))
        .env (0, 0.5f, 0.5f, 1.0f, 0.6f)
        .reverb (0.3f, 3.0f, 0.75f)
        .macro (0, "SWELL").mod (M::Macro1, envP (1, EnvP::Attack), 0.2f)
        .macro (1, "BRIGHT").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "HALL").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "cinematic", "wide", "evolving", "lush", "wavetable", "unison" });

    b.add ("Chords", "Stadium Saws", "Big, wide, chorused saw chords whose filter opens on every chord, for anthems, trance and pop drops. M1 bright, M2 chorus, M3 echo, M4 room.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 3, 0.24f)
        .wave (B, "Basic Shapes", 0.5f, 0.7f).tune (B, -1).unison (B, 2, 0.2f, 0.7f, 0.3f)
        .filter (0, FT::LadderLP24, 600.0f, 0.15f, 0.3f, 0.4f)
        .env (1, 0.04f, 0.5f, 0.5f, 0.3f).mod (M::Env2, cut (0), oct (3.2f))
        .env (0, 0.01f, 0.4f, 0.9f, 0.25f)
        .chorus (0.45f, 0.6f, 0.5f).delay (Eighth, 0.2f, 0.1f).reverb (0.22f, 2.0f)
        .macro (0, "BRIGHT").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "CHORUS").mod (M::Macro2, pid::ChorusDepth, 0.4f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "pop", "bright", "wide", "lush", "wavetable", "unison" });
}

} // namespace cnoidal::bank
