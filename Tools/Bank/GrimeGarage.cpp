// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Grime & Garage": pack 6 of docs/presets-500-plan.md, for grime and eskibeat,
// sino-grime, UK garage and 2-step, speed garage, bassline, UK funky, wave, future garage and deep
// 140. Like every pack made after that plan, each sound is held to its solid, polished and novelty
// checks as well as the style guide.
//
// The scene's signatures are small sounds by nature: a bare square that drops in pitch, a thin
// chord stab, a short tick. Here each one sits on a body: a sine or triangle at the root or an
// octave down, saturation from Tube or Tape, and a filter that follows the key, so a square lead
// or a stab is as full as a pad. Basses stop within 0.8 s of the key, the rest within 1.5 s; no
// bass has reverb, and every sound is mono below about 200 Hz. Macros follow R8: M1 tone, M2
// character, M3 time, M4 space (SUB on the basses). No name carries a genre word or an instrument
// the sound does not play; the drums are built on the Snare, Closed Hat and Bowed Metal samples.
//
// The brief, one line per sound (role, then behaviour):
//   Bass     Ice Square Bass (a square and a sine sub that both drop an octave into each note in
//            40 ms), Sub Low (a nearly pure sine that dives an octave into the note over a third
//            of a second), Talking Low (a saw through the Vowel effect, a new vowel on each note
//            from S1 in Per Note mode), Gargle Bass (detuned saws through a Formant filter swept
//            in dotted eighths), Skippy Sub (a short round sub that swings ghost notes from S1
//            while held), Deep Pressure (a nearly pure sub with a one-bar amp wobble), Whisper
//            Reese (detuned triangles beating slowly over a clean sine)
//   Pluck    Ice Click (a glassy square pluck with a pitch drop and a dotted-sixteenth echo),
//            Lacquer Pluck (a bright FM pluck that scoops up into the note), Bumpy Pluck (a pulse
//            pluck pushed by the Transient effect, a triplet-eighth echo), Snap Glass (a very
//            short, bright tick on the FM 7-1 table)
//   Lead     Cold Lead (a square over a sine an octave down, doubled an octave up by the Pitch
//            effect, a ping-pong echo), Pitched Chop Lead (a vocal formant tone chopped by the
//            Stutter effect and smeared an octave down by the Pitch effect), Rubber Lead (a square
//            through a bouncing ladder filter, 30 ms glide; the pitch bend opens the filter)
//   Drums    Metal Clank (the Bowed Metal sample ring-modulated into a clank), Pitched Snare (the
//            Snare sample up a fourth in a short room with pre-delay), Shuffle Hat (the Closed
//            Hat sample, velocity opening it; a held key rolls swung sixteenths)
//   Chords   Shuffle Chords (a minor-seventh stab with a triplet-eighth echo) (flagged),
//            Velvet Stab (a soft FM stab for ninths through a phaser) (flagged)
//   Vocal    Cut Syllable (a voiced formant tone that jumps vowel on every note, S1 Per Note),
//            Breath Chop (a short slice of the Breath sample, pitched, over a tone)
//   Pad      Sodium Pad (a Morph 24 band-pass sweeping slowly over a murky saw), Drizzle Pad
//            (a damp pad with the Grains effect drizzling an octave above it)
//   Sequence Skip Step Gate (a held chord gated in a 2-step skip by S1, S2 accents),
//            Chance Chop (a formant chord chopped by S1 and by the Stutter effect at 50 % chance)
//
// The two chords are flagged in the plan: stab chords of a kind the owner dropped before. They
// are built to sit with the kept Soft Focus chords (Pearl, Porcelain, Ribbon, Sway), not the
// dropped ones: a held body under the stab (sustain, not a 0.2 s blip), a root an octave below,
// FM or unison saws with a slow chorus, and a third of a second of release.

#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addGrimeGarage (Bank& b)
{
    b.pack ("Grime & Garage");

    // =========================================================================================
    // Bass
    // =========================================================================================
    b.add ("Bass", "Ice Square Bass", "An icy, hollow square bass for eskibeat and grime: a square and a clean sine sub that both drop an octave into every note in 40 ms, so each note lands with a cold blip. Play short, stabbing lines one note at a time; a new note cuts the last, and it stops a tenth of a second after you let go. M1 tone, M2 drop, M3 length, M4 sub; hard notes open the square, and the mod wheel hollows it.")
        .wave (A, "Square", 0.0f, 0.5f).phase (A, 0.0f, 0.0f).warp (A, WarpMode::Pwm, 0.0f)
        .wave (B, "Sine", 0.0f, 0.75f).phase (B, 0.0f, 0.0f).direct (B)
        .wave (C, "Pulse Width", 0.6f, 0.1f).tune (C, 1)
        .env (2, 0.0f, 0.04f, 0.0f, 0.04f).envShape (2, 0.0f, -0.3f, 0.0f)
        .mod (M::Env3, pitch (A), st (12.0f)).mod (M::Env3, pitch (B), st (12.0f)).mod (M::Env3, pitch (C), st (12.0f))
        .filter (0, FT::LP24, 1100.0f, 0.2f, 0.15f, 0.5f)
        .env (1, 0.0f, 0.25f, 0.35f, 0.15f).mod (M::Env2, cut (0), oct (1.5f))
        .env (0, 0.0015f, 0.6f, 0.75f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.35f, 0.6f, 0.8f)
        .tape (0.0f, 0.02f, 0.35f, 0.0f, 0.15f)
        .stereo (1.0f, 160.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, warpOf (A), 0.4f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DROP").mod (M::Macro2, envP (2, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.2f)
        .tags ({ "garage", "hip-hop", "hollow", "punchy", "dry", "warp", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Sub Low", "A deep sub that dives an octave into every note, the sub drop of grime made playable: a nearly pure sine warmed by a tube, with a soft triangle an octave up so it reads on small speakers. Play it on the roots one note at a time; each note starts an octave high and falls home in about a third of a second. M1 tone, M2 dive, M3 length, M4 sub; hard notes push the tube, and the mod wheel slows the dive.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.22f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (2, 0.0f, 0.32f, 0.0f, 0.1f).envShape (2, 0.0f, -0.55f, 0.0f)
        .mod (M::Env3, pitch (A), st (12.0f)).mod (M::Env3, pitch (B), st (12.0f))
        .filter (0, FT::LP12, 1800.0f, 0.05f, 0.0f, 0.5f)
        .env (0, 0.0015f, 0.9f, 0.7f, 0.12f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.4f, 0.5f, 0.7f)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.1f)
        .stereo (1.0f, 180.0f)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .mod (M::ModWheel, envP (2, EnvP::Decay), 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, level (B), 0.2f).mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "DIVE").mod (M::Macro2, envP (2, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.15f)
        .tags ({ "garage", "hip-hop", "sub", "deep", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Talking Low", "A talking saw bass for bassline and speed garage: a buzzing saw over a clean sine sub, through the Vowel effect, whose vowel jumps to a new place on every note and glides into it as the note speaks, so a run of notes says a different word each time. Play bouncy, octave-jumping lines; overlapping notes slide, and a new note cuts the last. M1 tone, M2 talk, M3 length, M4 sub; hard notes talk wider, and the mod wheel sets the vowel moving inside the note.")
        .wave (A, "Analog Saw", 0.0f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.7f).phase (B, 0.0f, 0.0f).direct (B)
        .filter (0, FT::LP24, 1800.0f, 0.15f, 0.1f, 0.4f)
        .env (1, 0.0f, 0.3f, 0.4f, 0.15f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.0015f, 0.6f, 0.75f, 0.1f)
        .mono (0.04f, true)
        .seq (0, { -1.0f, 0.6f, -0.2f, 1.0f, 0.1f, -0.7f, 0.4f }, Sixteenth, SeqMode::PerNote)
        .modBi (M::Seq1, pid::VowelVowel, 0.4f)
        .env (2, 0.0f, 0.5f, 0.0f, 0.1f).mod (M::Env3, pid::VowelVowel, -0.3f)
        .dist (DistType::Tube, 0.4f, 0.7f, 0.8f)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.15f)
        .vowel (2.0f, 0.55f, -4.0f, 3.0f, 0.0f, 0.25f, 0.75f)
        .eq (3.0f, 0.0f, -2.0f, 1000.0f, 110.0f, 6000.0f)
        .stereo (1.0f, 160.0f)
        .mod (M::Velocity, cut (0), oct (0.8f)).mod (M::Velocity, pid::VowelFollow, 0.25f)
        .mod (M::ModWheel, pid::VowelDepth, 0.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "TALK").mod (M::Macro2, pid::VowelRes, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.25f)
        .tags ({ "garage", "gritty", "aggressive", "rhythmic", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Gargle Bass", "A warped, gargling bass for speed garage and bassline: three detuned saws through a formant filter that sweeps in dotted eighths, locked to the tempo, over a clean sine sub. Hold notes to hear it gargle, or play short ones for a bark; overlapping notes slide. M1 tone, M2 gargle, M3 length, M4 sub; hard notes open it, and the mod wheel makes the formant sharper.")
        .wave (A, "Analog Saw", 0.0f, 0.55f).unison (A, 3, 0.12f, 0.7f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.75f).phase (B, 0.0f, 0.0f).direct (B)
        .filter (0, FT::Formant, 800.0f, 0.45f, 0.15f, 0.3f).morph (0, 0.4f)
        .filter (1, FT::LP24, 2600.0f, 0.1f, 0.0f, 0.4f)
        .lfo (1, LfoShape::triangle(), EighthD, LfoMode::Trigger).mod (M::Lfo2, morphOf (0), 0.3f)
        .env (0, 0.0015f, 0.5f, 0.75f, 0.1f)
        .mono (0.03f, true)
        .dist (DistType::SoftClip, 0.45f, 0.7f, 0.8f)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.15f)
        .stereo (1.0f, 170.0f)
        .mod (M::Velocity, cut (1), oct (0.8f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.5f))
        .macro (1, "GARGLE").mod (M::Macro2, morphOf (0), 0.3f).mod (M::Macro2, reso (0), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.15f)
        .tags ({ "garage", "gritty", "dirty", "rhythmic", "dry", "unison", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Skippy Sub", "A short, round sub for UK funky: a sine with a soft triangle an octave up that, held, skips into quiet ghost notes on the swung sixteenths after it. Tap short notes for a plain round sub, or hold one to hear the ghosts fill the bar. M1 tone, M2 swing, M3 length, M4 sub; hard notes are brighter, and the mod wheel brings up its octave.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.35f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .seq (0, { 1.0f, 1.0f, -1.0f, 0.35f,   -1.0f, -1.0f, 0.4f, -1.0f,   0.85f, -1.0f, -1.0f, 0.3f,   -1.0f, 0.35f, -1.0f, -1.0f }, Sixteenth, SeqMode::Trigger)
        .seqSlidesAll (0, 0.08f).seqSwing (0, 0.35f)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .filter (0, FT::LP12, 900.0f, 0.05f, 0.0f, 0.5f)
        .env (0, 0.0015f, 0.3f, 0.6f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.35f, 0.5f, 0.7f)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.1f)
        .stereo (1.0f, 180.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, level (B), 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SWING").mod (M::Macro2, seqParam (0, SeqP::Swing), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f).mod (M::Macro3, seqParam (0, SeqP::Glide), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.15f)
        .tags ({ "garage", "sub", "rhythmic", "short", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Deep Pressure", "A heavy, nearly pure sub for deep 140 that leans in and out once a bar, locked to the tempo, its octave swelling as it leans in: a sine with a quiet octave, pressed by a tube. Hold long notes under half-time drums and let the wobble breathe with the bar. M1 tone, M2 pressure, M3 length, M4 sub; hard notes press harder, and the mod wheel deepens the wobble.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .wave (C, "Tube Bass", 0.3f, 0.12f)
        .lfo (1, LfoShape::sine(), Bar1, LfoMode::Trigger).lfoPhase (1, 0.25f)
        .mod (M::Lfo2, pid::AmpLevel, 0.15f).mod (M::Lfo2, level (B), 0.2f).mod (M::Lfo2, level (C), 0.1f).mod (M::Lfo2, level (A), 0.15f, M::ModWheel)
        .amp (0.8f)
        .filter (0, FT::LP12, 700.0f, 0.1f, 0.0f, 0.5f).mod (M::Lfo2, cut (0), oct (1.0f))
        .env (0, 0.0015f, 0.9f, 0.8f, 0.12f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.45f, 0.55f, 0.6f)
        .tape (0.0f, 0.02f, 0.35f, 0.0f, 0.15f)
        .stereo (1.0f, 180.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (B), 0.1f)
        .macro (1, "PRESSURE").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.15f)
        .tags ({ "dubstep", "garage", "sub", "deep", "dark", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Whisper Reese", "A soft, gentle reese for wave: detuned triangles an octave up and a touch of saw at the root, beating slowly against each other over a clean sine sub, with a slow chorus above the low end. Hold long notes and let the phase roll; overlapping notes slide. M1 tone, M2 phase, M3 length, M4 sub; hard notes open it, and the mod wheel widens the beating.")
        .wave (A, "Triangle", 0.0f, 0.55f).tune (A, 1).unison (A, 2, 0.1f, 0.5f, 0.6f)
        .wave (B, "Tri to Saw", 0.25f, 0.45f).tune (B, 0, 0, 9.0f)
        .wave (C, "Sine", 0.0f, 0.8f).phase (C, 0.0f, 0.0f).direct (C)
        .lfo (1, LfoShape::triangle(), Bars2, LfoMode::Trigger).mod (M::Lfo2, pos (B), 0.2f)
        .filter (0, FT::LP24, 1400.0f, 0.1f, 0.05f, 0.4f)
        .env (0, 0.002f, 0.6f, 0.85f, 0.12f)
        .mono (0.06f, true)
        .chorus (0.2f, 0.25f, 0.35f)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 180.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, detuneOf (A), 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "PHASE").mod (M::Macro2, detuneOf (A), 0.1f).mod (M::Macro2, pos (B), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SUB").mod (M::Macro4, level (C), 0.15f)
        .tags ({ "garage", "trap", "soft", "detuned", "dark", "dry", "glide", "unison", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Pluck
    // =========================================================================================
    b.add ("Pluck", "Ice Click", "A glassy square pluck for grime and eskibeat melodies: a square with glass partials that drops an octave into the note in 30 ms, over a sine an octave down, with a short echo on the dotted sixteenth. Play quick, stabbing phrases; each note clicks in cold and fades within half a second. M1 tone, M2 ice, M3 length, M4 echo; hard notes are brighter.")
        .wave (A, "Square", 0.0f, 0.65f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .wave (C, "Glass", 0.3f, 0.18f).tune (C, 1)
        .env (2, 0.0f, 0.03f, 0.0f, 0.03f).envShape (2, 0.0f, -0.3f, 0.0f)
        .mod (M::Env3, pitch (A), st (12.0f)).mod (M::Env3, pitch (C), st (12.0f))
        .filter (0, FT::LP24, 900.0f, 0.2f, 0.0f, 0.6f)
        .env (1, 0.0f, 0.18f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (2.5f))
        .env (0, 0.001f, 0.45f, 0.0f, 0.25f)
        .voices (8)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.15f)
        .delay (SixteenthD, 0.28f, 0.14f).delayTone (300.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "ICE").mod (M::Macro2, level (C), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "garage", "hip-hop", "glassy", "plucky", "wavetable", "velocity" });

    b.add ("Pluck", "Lacquer Pluck", "A bright, lacquered FM pluck that scoops up into every note, for sino-grime lines: a sine struck by a partial an octave and a fifth up, over a soft triangle an octave down. Play quick pentatonic runs and let the scoop give each note a lilt. M1 tone, M2 scoop, M3 length, M4 space; hard notes strike brighter.")
        .wave (A, "Sine", 0.0f, 0.7f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .env (1, 0.0f, 0.22f, 0.05f, 0.2f).mod (M::Env2, xmodOf (A), 0.3f)
        .env (2, 0.0f, 0.045f, 0.0f, 0.05f).mod (M::Env3, pitch (A), -st (3.0f)).mod (M::Env3, pitch (B), -st (3.0f))
        .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1)
        .filter (0, FT::LP12, 7000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.001f, 0.6f, 0.0f, 0.25f)
        .voices (8)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.15f)
        .chorus (0.15f, 0.4f, 0.3f)
        .reverb (0.08f, 1.0f, 0.4f, 0.6f).reverbTone (250.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "SCOOP").mod (M::Macro2, envP (2, EnvP::Decay), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "garage", "hip-hop", "bright", "plucky", "fm", "wavetable", "velocity" });

    b.add ("Pluck", "Bumpy Pluck", "A bumpy 2-step pluck: a hollow pulse through a ladder filter that snaps shut, its front pushed hard by the Transient effect, over a sine an octave down, with an echo on the triplet eighth that shuffles behind every note. Play skippy offbeat phrases and let the echo swing them. M1 tone, M2 bump, M3 length, M4 echo; hard notes snap brighter.")
        .wave (A, "Pulse Width", 0.4f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 800.0f, 0.3f, 0.2f, 0.5f)
        .env (1, 0.0f, 0.2f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (2.2f))
        .env (0, 0.001f, 0.5f, 0.0f, 0.2f)
        .voices (8)
        .tape (0.0f, 0.02f, 0.35f, 0.0f, 0.15f)
        .transient (0.6f, -0.3f, 0.5f)
        .delay (EighthT, 0.25f, 0.14f).delayTone (300.0f, 4500.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BUMP").mod (M::Macro2, pid::TransAttack, 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "garage", "punchy", "plucky", "rhythmic", "analog", "wavetable", "velocity" });

    b.add ("Pluck", "Snap Glass", "A very short, very bright FM tick for the melodic rhythms of grime: the FM 7-1 table struck open and snapping shut in a tenth of a second, its partials high above a short sine at its root. Play tight, fast figures; it stays out of the way between notes. M1 tone, M2 snap, M3 length, M4 space; hard notes strike brighter.")
        .wave (A, "FM 7-1", 0.35f, 0.55f).tune (A, -1)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.08f, 0.0f, 0.08f).mod (M::Env2, pos (A), 0.4f)
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.0005f, 0.18f, 0.0f, 0.12f)
        .voices (8)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.15f)
        .transient (0.4f, -0.5f, 0.6f)
        .reverb (0.06f, 0.8f, 0.3f, 0.6f).reverbTone (300.0f, 6000.0f, 20.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, pos (A), 0.25f)
        .macro (1, "SNAP").mod (M::Macro2, pid::TransAttack, 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.12f)
        .tags ({ "garage", "hip-hop", "bright", "short", "percussive", "wavetable", "velocity" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "Cold Lead", "A cold square lead for grime: a square over a soft sine an octave down, doubled an octave up by the Pitch effect at a fifth of its level, with a ping-pong echo on the dotted eighth. Play short, hard-edged phrases one note at a time; overlapping notes slide a little. M1 tone, M2 octave, M3 length, M4 echo; hard notes open it, and the mod wheel adds vibrato.")
        .wave (A, "Square", 0.0f, 0.5f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP24, 1600.0f, 0.15f, 0.1f, 0.5f)
        .env (1, 0.0f, 0.35f, 0.4f, 0.2f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.002f, 1.0f, 0.8f, 0.2f)
        .mono (0.02f, true)
        .dist (DistType::Tube, 0.3f, 0.5f, 0.8f)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.15f)
        .pitchFx (12, 0.2f, 0.0f, 0.7f, 50.0f)
        .delay (EighthD, 0.28f, 0.12f).delayTone (300.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .wheelVibrato (18.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "OCTAVE").mod (M::Macro2, pid::PitchMix, 0.25f).mod (M::Macro2, pid::PitchTone, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.15f).mod (M::Macro4, pid::DelayFb, 0.1f)
        .tags ({ "garage", "hip-hop", "hollow", "punchy", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Pitched Chop Lead", "A pitched chop lead for future garage, made by synthesis: a vocal formant tone whose vowel moves on every note, chopped now and then by the Stutter effect and smeared an octave down by the Pitch effect, over a sine an octave below. Play sparse, emotional phrases with gaps between them; overlapping notes glide like a pitched vocal. M1 tone, M2 chop, M3 length, M4 space; hard notes open the vowel, and the mod wheel adds vibrato.")
        .wave (A, "Vowels", 0.3f, 0.55f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::Formant, 1000.0f, 0.35f, 0.0f, 0.5f).morph (0, 0.2f).gain (0, 4.0f)
        .env (1, 0.0f, 0.25f, 0.3f, 0.2f).mod (M::Env2, morphOf (0), 0.35f).mod (M::Env2, pos (A), 0.2f)
        .env (0, 0.002f, 0.8f, 0.7f, 0.2f)
        .mono (0.06f, true)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .pitchFx (-12, 0.18f, 0.25f, 0.6f, 35.0f)
        .stutter (Sixteenth, 0.3f, 3, 0.25f, 0.2f, 1.0f)
        .reverb (0.1f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (0), 0.2f)
        .wheelVibrato (20.0f, 5.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "CHOP").mod (M::Macro2, pid::StutChance, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "garage", "airy", "glitchy", "glide", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Rubber Lead", "A rubbery square lead that bounces into every note: a square through a resonant ladder filter that pops open and settles, over a sine an octave down, gliding 30 ms between overlapping notes. Bend it: the pitch bend also opens the filter as it bends up and darkens it bending down, and with MPE each note bends and opens on its own. M1 tone, M2 rubber, M3 length, M4 echo; hard notes pop harder, and the mod wheel and an MPE slide add resonance.")
        .wave (A, "Square", 0.0f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 700.0f, 0.45f, 0.25f, 0.5f).gain (0, 4.0f)
        .env (1, 0.0f, 0.18f, 0.25f, 0.15f).mod (M::Env2, cut (0), oct (2.2f))
        .env (0, 0.002f, 0.9f, 0.8f, 0.18f)
        .mono (0.03f, true).bend (2)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, reso (0), 0.2f)
        .dist (DistType::Tube, 0.3f, 0.5f, 0.8f)
        .tape (0.0f, 0.02f, 0.3f, 0.0f, 0.15f)
        .delay (Eighth, 0.22f, 0.1f).delayTone (300.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::PitchBend, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, reso (0), 0.25f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "RUBBER").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f).mod (M::Macro2, reso (0), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.15f).mod (M::Macro4, pid::DelayFb, 0.1f)
        .tags ({ "garage", "hip-hop", "punchy", "analog", "wavetable", "velocity", "mod-wheel", "mpe", "mono" });

    // =========================================================================================
    // Drums
    // =========================================================================================
    b.add ("Drums", "Metal Clank", "A short metal clank for grime percussion: the start of the Bowed Metal sample ring-modulated by an uneven sine into a clang, with a click and a low thump under it, clipped dense. It follows the key you play, so a few notes make a tuned metal pattern; a new hit cuts the last. M1 tone, M2 clang, M3 length, M4 room; hard hits clank brighter.")
        .wave (A, "Sine", 0.0f, 0.0f).tune (A, 0, 6, 38.0f)
        .sample (B, "Bowed Metal", 1.0f)
        .xmod (B, XmodMode::RM, XmodSrc::OscA, 0.55f)
        .wave (C, "Sine", 0.0f, 0.8f).tune (C, -1).phase (C, 0.0f, 0.0f)
        .env (2, 0.0f, 0.03f, 0.0f, 0.03f).mod (M::Env3, pitch (C), st (7.0f))
        .noise (NoiseType::Blue, 0.12f, 0.3f)
        .filter (0, FT::LP12, 9000.0f, 0.05f, 0.0f, 0.2f)
        .env (0, 0.0005f, 0.35f, 0.0f, 0.1f).envShape (0, 0.0f, -0.5f, -0.4f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.8f, 1.0f, 0.8f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.1f)
        .transient (0.2f, -0.3f, 0.5f, 6.0f)
        .reverb (0.0f, 0.6f, 0.3f, 0.5f).reverbTone (300.0f, 8000.0f, 15.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .macro (0, "TONE").mod (M::Macro1, cut (0), -oct (2.0f))
        .macro (1, "CLANG").mod (M::Macro2, xmodOf (B), 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "garage", "hip-hop", "metallic", "percussive", "short", "sample", "wavetable", "velocity", "mono" });

    b.add ("Drums", "Pitched Snare", "A crisp snare tuned up a fourth, for 2-step and UK garage: the Snare sample with the Snare Crack on top, a sharpened front and a short, tight room that opens just after the hit. Every key plays the same drum. M1 tone, M2 snap, M3 length, M4 room; hard hits snap harder.")
        .sample (A, "Snare", 1.0f).fixedPitch (A).tune (A, 0, 5)
        .sample (B, "Snare Crack", 0.35f).fixedPitch (B).tune (B, 0, 5)
        .filter (0, FT::LP12, 11000.0f, 0.05f)
        .env (0, 0.0005f, 0.32f, 0.0f, 0.12f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.35f, 0.5f, 0.9f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.1f)
        .transient (0.5f, -0.2f, 0.5f)
        .reverb (0.12f, 0.45f, 0.3f, 0.5f).reverbTone (250.0f, 8000.0f, 18.0f)
        .eq (0.0f, 2.0f, -1.0f, 220.0f, 120.0f, 8000.0f, 1.2f)
        .mod (M::Velocity, pid::TransAttack, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), -oct (2.0f))
        .macro (1, "SNAP").mod (M::Macro2, pid::TransAttack, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.08f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "garage", "punchy", "short", "sample", "velocity", "mono" });

    b.add ("Drums", "Shuffle Hat", "A closed hat whose decay opens the harder you hit it: the Closed Hat sample, with the Open Hat sample coming in under hard hits. Tap it for single hits, or hold a key and it rolls sixteenths with a heavy swing, the hat pattern of 2-step. M1 tone, M2 open, M3 length, M4 room; hard hits open it.")
        .sample (A, "Closed Hat", 1.0f).fixedPitch (A)
        .sample (B, "Open Hat", 0.0f).fixedPitch (B)
        .filter (0, FT::HP12, 350.0f, 0.05f)
        .env (0, 0.0005f, 0.08f, 0.0f, 0.05f)
        .voices (4)
        .arp (ArpMode::Up, Sixteenth, 0.4f, 1, 0.5f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.1f)
        .transient (0.3f, -0.1f, 0.6f, 8.0f)
        .reverb (0.0f, 0.5f, 0.3f, 0.5f).reverbTone (400.0f, 9000.0f, 15.0f)
        .mod (M::Velocity, envP (0, EnvP::Decay), 0.2f).mod (M::Velocity, level (B), 0.35f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "OPEN").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.15f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "garage", "rhythmic", "short", "sample", "arp", "velocity" });

    // =========================================================================================
    // Chords (flagged in the plan)
    // =========================================================================================
    b.add ("Chords", "Shuffle Chords", "Full, punchy stab chords for UK garage and 2-step, made for minor sevenths: two saws a few cents apart and a hollow drawbar-like wave over a triangle an octave down, a filter that snaps open on each chord, and an echo on the triplet eighth that shuffles after it. Stab short chords on the offbeats, or hold them and they stay full; they stop a third of a second after you let go. M1 tone, M2 shuffle, M3 length, M4 space; hard notes and aftertouch open it, and the mod wheel adds vibrato.")
        .wave (A, "Analog Saw", 0.0f, 0.4f).unison (A, 2, 0.07f, 0.6f, 0.5f)
        .wave (B, "Organ", 0.35f, 0.4f)
        .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1)
        .filter (0, FT::LP24, 1900.0f, 0.3f, 0.1f, 0.5f)
        .env (1, 0.0f, 0.3f, 0.45f, 0.3f).mod (M::Env2, cut (0), oct (1.5f))
        .env (0, 0.002f, 1.4f, 0.62f, 0.3f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.4f, 0.0f, 0.2f)
        .chorus (0.15f, 0.3f, 0.3f)
        .delay (EighthT, 0.3f, 0.14f).delayTone (300.0f, 5000.0f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SHUFFLE").mod (M::Macro2, pid::DelayFb, 0.2f).mod (M::Macro2, pid::DelayMix, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "garage", "punchy", "warm", "rhythmic", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "Velvet Stab", "Soft, velvety stab chords for UK funky and speed garage, made for ninths: a sine modulated an octave up, so hard notes bloom into a brighter buzz and soft ones stay warm, over a triangle an octave down, through a slow phaser. Stab short chords or hold them; they stop a third of a second after you let go. M1 tone, M2 phase, M3 length, M4 space; hard notes and aftertouch bloom brighter, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.65f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.18f)
        .env (1, 0.0f, 0.35f, 0.15f, 0.3f).mod (M::Env2, xmodOf (A), 0.2f)
        .wave (C, "Triangle", 0.0f, 0.18f).tune (C, -1)
        .env (0, 0.002f, 1.4f, 0.62f, 0.32f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .phaser (0.35f, 0.35f, 0.4f, 1800.0f, 0.35f, 0.15f)
        .chorus (0.1f, 0.3f, 0.3f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::Aftertouch, xmodOf (A), 0.08f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.08f)
        .macro (1, "PHASE").mod (M::Macro2, pid::PhaserDepth, 0.3f).mod (M::Macro2, pid::PhaserFb, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "garage", "r&b", "soft", "warm", "fm", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Vocal
    // =========================================================================================
    b.add ("Vocal", "Cut Syllable", "Synthetic vocal chops: a voiced formant tone over a saw and a clean sine at the root, whose vowel jumps to a new place on every note and opens as the note speaks, so a run of notes sounds like cut-up syllables. Play short rhythmic notes or held chords, each note its own vowel; they stop a third of a second after you let go. M1 tone, M2 syllable, M3 length, M4 space; hard notes are brighter, and aftertouch opens the vowel.")
        .wave (A, "Glottal", 0.3f, 0.5f)
        .wave (B, "Analog Saw", 0.0f, 0.25f).tune (B, 0, 0, 6.0f)
        .wave (C, "Sine", 0.0f, 0.45f).phase (C, 0.0f, 0.0f).direct (C)
        .filter (0, FT::Formant, 1000.0f, 0.4f, 0.0f, 0.3f).morph (0, 0.5f).gain (0, 4.0f)
        .env (1, 0.0f, 0.8f, 0.0f, 0.3f).mod (M::Env2, cut (0), 0.1f)
        .seq (0, { -1.0f, 0.5f, 1.0f, -0.4f, 0.2f, -0.8f, 0.8f }, Sixteenth, SeqMode::PerNote)
        .modBi (M::Seq1, morphOf (0), 0.45f)
        .env (0, 0.003f, 0.5f, 0.85f, 0.3f)
        .voices (6)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .chorus (0.2f, 0.3f, 0.3f)
        .reverb (0.08f, 1.2f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, morphOf (0), 0.15f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "SYLLABLE").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "garage", "rhythmic", "glitchy", "sequencer", "wavetable", "velocity", "aftertouch" });

    b.add ("Vocal", "Breath Chop", "Pitched breath chops for future garage: a short slice of the Breath sample looped and tuned to the key, over a soft tone at the root and an octave down, with the Stutter effect catching a piece of it now and then. Hold chords for a breathing, pitched bed, or play single notes as breathy stabs; they stop a third of a second after you let go. M1 tone, M2 chop, M3 length, M4 space; hard notes are breathier.")
        .sample (A, "Breath", 0.8f, 0.3f).loop (A, LoopMode::Forward, 0.3f, 0.45f, 0.3f)
        .wave (B, "Triangle", 0.0f, 0.25f).phase (B, 0.0f, 0.0f)
        .wave (C, "Sine", 0.0f, 0.35f).tune (C, -1).phase (C, 0.0f, 0.0f).direct (C)
        .filter (0, FT::BP12, 1400.0f, 0.25f, 0.0f, 0.5f)
        .env (0, 0.003f, 0.4f, 0.8f, 0.3f)
        .voices (6)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .stutter (Sixteenth, 0.35f, 2, 0.3f, 0.0f, 1.0f)
        .reverb (0.1f, 1.3f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, level (A), 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.6f)).mod (M::Macro1, level (A), 0.15f)
        .macro (1, "CHOP").mod (M::Macro2, pid::StutChance, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "garage", "airy", "organic", "sample", "wavetable", "velocity" });

    // =========================================================================================
    // Pad
    // =========================================================================================
    b.add ("Pad", "Sodium Pad", "A murky streetlight pad for future garage and wave: a saw pair and a pulse through a band-pass that sweeps slowly over two bars, locked to the tempo, over a clean sine an octave down, on worn tape. Hold chords through the night; they speak at once and stop a third of a second after you let go. M1 tone, M2 murk, M3 length, M4 space; hard notes and aftertouch open it, and the mod wheel sharpens the sweep.")
        .wave (A, "Analog Saw", 0.0f, 0.45f).unison (A, 2, 0.08f, 0.6f, 0.6f)
        .wave (B, "Pulse Width", 0.5f, 0.35f).tune (B, 0, 0, -6.0f)
        .wave (C, "Sine", 0.0f, 0.4f).tune (C, -1).phase (C, 0.0f, 0.0f).direct (C)
        .filter (0, FT::Morph24, 700.0f, 0.35f, 0.15f, 0.4f).morph (0, 0.5f)
        .lfo (1, LfoShape::triangle(), Bars2, LfoMode::Trigger).lfoPhase (1, 0.25f).mod (M::Lfo2, cut (0), oct (0.9f))
        .env (0, 0.008f, 1.0f, 0.9f, 0.35f)
        .voices (8)
        .tape (0.05f, 0.03f, 0.35f, 0.06f, 0.35f)
        .chorus (0.2f, 0.25f, 0.35f)
        .reverb (0.1f, 1.5f, 0.5f, 0.6f).reverbTone (200.0f, 5000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.5f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "MURK").mod (M::Macro2, pid::TapeAge, 0.3f).mod (M::Macro2, pid::TapeSat, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "garage", "dark", "evolving", "analog", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Drizzle Pad", "A damp, warm pad with a fine drizzle on top, for future garage: soft sine octaves and a low saw pair over a triangle an octave down, with the Grains effect scattering little grains of it an octave above. Hold chords and let the drizzle patter over them; they speak at once and stop a third of a second after you let go. M1 tone, M2 drizzle, M3 length, M4 space; hard notes are brighter, aftertouch thickens the drizzle, and the mod wheel brings more of it.")
        .wave (A, "Sine Octaves", 0.2f, 0.45f)
        .wave (B, "Analog Saw", 0.0f, 0.3f).unison (B, 2, 0.06f, 0.6f, 0.5f)
        .wave (C, "Triangle", 0.0f, 0.4f).tune (C, -1)
        .noise (NoiseType::Pink, 0.05f, 0.2f, false, 0.8f)
        .lfo (1, LfoShape::sine(), Bar1, LfoMode::Trigger).mod (M::Lfo2, pos (A), 0.2f)
        .filter (0, FT::LP24, 1700.0f, 0.12f, 0.0f, 0.4f)
        .env (0, 0.008f, 1.0f, 0.9f, 0.35f)
        .voices (8)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.25f)
        .grains (140.0f, 35.0f, 24.0f, 12.0f, 0.65f, 0.2f, 0.22f)
        .reverb (0.08f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, pid::GrainDensity, 0.2f)
        .mod (M::ModWheel, pid::GrainMix, 0.25f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "DRIZZLE").mod (M::Macro2, pid::GrainDensity, 0.3f).mod (M::Macro2, pid::GrainSpray, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "garage", "warm", "soft", "airy", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Sequence
    // =========================================================================================
    b.add ("Sequence", "Skip Step Gate", "A held chord gated in the skipping rhythm of 2-step: a stack of three saws and a hollow drawbar-like wave over a triangle an octave down, cut into a syncopated sixteenth pattern by S1, with S2 accenting every third sixteenth across it. Hold a chord for a bar or more and the gate plays the groove; it adds no notes of its own. M1 tone, M2 accent, M3 length, M4 space; hard notes open it.")
        .wave (A, "Analog Saw", 0.0f, 0.35f).unison (A, 3, 0.08f, 0.6f, 0.5f)
        .wave (B, "Organ", 0.5f, 0.45f)
        .wave (C, "Triangle", 0.0f, 0.35f).tune (C, -1)
        .filter (0, FT::LP24, 1300.0f, 0.2f, 0.1f, 0.5f)
        .seq (0, { 1, 1, -1, 1,   -1, -1, 1, -1,   -1, 1, 1, -1,   1, -1, -1, -1 }, Sixteenth, SeqMode::Trigger).seqSlidesAll (0, 0.08f)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .seq (1, { 1, -1, -1 }, Sixteenth, SeqMode::Trigger).modUni (M::Seq2, cut (0), oct (1.2f))
        .env (0, 0.003f, 0.5f, 0.7f, 0.2f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .chorus (0.15f, 0.3f, 0.3f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "ACCENT").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, seqParam (0, SeqP::Glide), 0.4f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "garage", "rhythmic", "punchy", "sequencer", "unison", "wavetable", "velocity" });

    b.add ("Sequence", "Chance Chop", "A vocal formant chord chopped in sixteenths by S1, with the Stutter effect grabbing a sixteenth and repeating it at 50 % chance, so every bar skips differently. Hold a chord for a few bars and let it chop and stumble; it adds no notes of its own. M1 tone, M2 chance, M3 length, M4 space; hard notes open the vowel.")
        .wave (A, "Dual Formant", 0.3f, 0.6f)
        .wave (B, "Analog Saw", 0.0f, 0.35f).unison (B, 2, 0.07f, 0.6f, 0.5f)
        .wave (C, "Triangle", 0.0f, 0.45f).tune (C, -1)
        .filter (0, FT::Formant, 1000.0f, 0.35f, 0.0f, 0.3f).morph (0, 0.3f).gain (0, 4.0f)
        .lfo (1, LfoShape::triangle(), Bar1, LfoMode::Trigger).mod (M::Lfo2, morphOf (0), 0.2f)
        .seq (0, { 1, -1, 1, 1,   -1, 1, -1, 1 }, Sixteenth, SeqMode::Trigger).seqSlidesAll (0, 0.08f)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .env (0, 0.003f, 1.0f, 1.0f, 0.2f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .stutter (Sixteenth, 0.5f, 2, 0.3f, 0.0f, 1.0f)
        .reverb (0.05f, 1.0f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (0), 0.2f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "CHANCE").mod (M::Macro2, pid::StutChance, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, seqParam (0, SeqP::Glide), 0.4f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "garage", "rhythmic", "glitchy", "sequencer", "unison", "wavetable", "velocity" });
}

} // namespace cnoidal::bank
