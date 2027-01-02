// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Blown Out": the harsh camp of rap and club music, pack 2 of
// docs/presets-500-plan.md. Its scenes are drift phonk and Memphis-revival phonk, Brazilian funk
// (mandelão, bruxaria, automotivo), rage's distorted side, jerk and digicore; none of them is named
// in a sound's name, only in its notes.
//
// The pack leans on the drives the bank had barely used: Rectify, Sine Fold, Wavefold, Multiband,
// Transient and Shifter. Distortion makes a sound loud but can leave it small and brittle, so every
// sound here keeps a clean, full low end under its driven layer (a sine or triangle at the root or
// an octave down, and the drive mixed in parallel so the clean floor passes), and tames the 3 to
// 8 kHz fizz with the distortion's tone, a top cut in the EQ or the Multiband's high band. Every
// melodic sound gets drift, tape, velocity to its bite and a mono low end, and keeps its macros in
// R8's order: M1 tone, M2 character, M3 time and M4 space (on the basses M4 is SUB or KNOCK), with
// M3 and M4 dry and short at zero.
//
// Loud, not spiky. A short, driven sound reaches its peak long before its body, so the levelling
// (the loudest 400 ms against a -3 dBFS peak) left the first drafts of the plucks, the clap, the
// hat and the sequences 4 to 17 dB under the bank's loudness. What brought them up without
// flattening them: the Transient effect turning the strike down and the ring up, and the drive
// (or the tape) moved to the end of the chain, where it rounds off the chord's summed peaks; the
// plucks ring for about 0.3 s where the plan said 90 ms, the strike still gone within 0.1 s. Every
// sound now levels within 2 dB of the bank's -17 LUFS except Crushed Clap (-20.8), Choke Pattern
// (-20.2, its accents and chokes are the point) and Burst Hat (-24.8, where the bank's own closed
// hats sit: the Closed Hat sample is over in a tenth of a second). Each macro moves the level by
// less than 3 dB; where one drives harder it also trims the drive's output.
//
// The brief, one line per sound:
//   Lead      Needle Squeal (a high sine whipping up into each note, hard clipped), Fried Lead
//             (a detuned saw stack wavefolded, then crushed; each tail falls a semitone), Flip Lead
//             (a formant square with a 15 ms pitch flick and no glide), Sprayed Lead (a pulse
//             through Grains and Stutter), Wail Lead (a square LFO whooping the pitch 3 semitones
//             either way at 1/8, hard clipped)
//   Bass      Cone Rattle (a sine through Rectify with its attack pushed), Hammer Sub (a 250 ms
//             tuned sub, Sine Fold and Transient), Gravel Bass (a downsampled saw through a ladder
//             HP24 over a clean DIRECT sub), Smoke Bass (legato, 120 ms slides, Tape and Multiband)
//   Pluck     Clank Tone (two detuned pulses through BP 24 and Rectify, a 0.1 s strike), Rust Tone (ring-
//             modulated squares through a ladder BP12 and Bitcrush), Spark Tone (a 7:2 FM blip
//             through the Shifter at +40 Hz), Bent Can (a hollow clank that drops 2 semitones in
//             60 ms, crushed)
//   Drums     Clipped Kick (the Kick sample clipped toward a square), Crushed Clap (the Clap sample
//             at 6 bits through Multiband), Glass Knock (the Glass Hit sample 7 semitones down with
//             Transient), Burst Hat (the Closed Hat sample downsampled, a 1/32 Stutter roll on M1)
//   Chords    Shred Chords (Hyper's 7 voices into Hard Clip into Multiband), Static Chords (a 4-bit,
//             6 kHz top over a clean low end, gated by a square Tremolo at 1/16); both flagged for
//             the owner's ear
//   FX        Blackout Drop (a one-bar dive and crush to silence), Blare Burst (a clipped square
//             stack with a pitch fall, repeated three times by Stutter), Engine Rev (a saw the mod
//             wheel revs, through Rectify)
//   Vocal     Chipmunk Shout (the Choir Ehh sample an octave up with its formants up, clipped)
//   Sequence  Choke Pattern (the clank tone in accented 16ths with chokes from S1), Crusher Roll (a
//             held note rolling in 1/16 triplets that crush harder as they roll, S2 to the bits)
//
// Needle Squeal and Smoke Bass switch MPE on: the pack's 25 would otherwise pull the bank's MPE
// share under the 5 % that `coverage` holds it to.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

// A hit for a step: full at once, held most of the step, then falling to `end`.
static LfoShape heldHit (float hold, float level, float end)
{
    LfoShape s;
    s.add (0.0f, 1.0f);
    s.add (hold, level, -0.3f);
    s.add (1.0f, end);
    return s;
}

void addBlownOut (Bank& b)
{
    b.pack ("Blown Out");

    // =========================================================================================
    // Leads
    // =========================================================================================
    b.add ("Lead", "Needle Squeal", "A piercing, whistling squeal that whips up into each note from an octave below and clips hard, over a clean sine an octave under it, for the sirens and squeals of Brazilian funk and bruxaria. Play it one note at a time high on the keyboard, short or held; hard notes clip harder, the mod wheel adds a fast vibrato, and on an MPE controller each note bends on its own and clips harder as you slide up the key. M1 tone, M2 clip, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.85f).tune (A, 1)
        .wave (B, "Sine", 0.0f, 0.45f)
        .wave (C, "Triangle", 0.0f, 0.2f).tune (C, 1, 0, 9.0f)
        .env (1, 0.0f, 0.045f, 0.0f, 0.02f).mod (M::Env2, pitch (A), -st (12.0f)).mod (M::Env2, pitch (C), -st (12.0f))
        .filter (0, FT::LP12, 4500.0f, 0.1f, 0.0f, 0.2f)
        .env (0, 0.001f, 0.6f, 0.75f, 0.12f)
        .mono (0.0f, false)
        .env (2, 0.001f, 0.5f, 0.0f, 0.2f).mod (M::Env3, pid::DistDrive, 0.25f)
        .dist (DistType::HardClip, 0.35f, 0.75f, 0.55f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (1.5f, 0.0f, -4.0f, 1000.0f, 150.0f, 5000.0f)
        .delay (EighthD, 0.3f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, pid::DistDrive, 0.25f)
        .wheelVibrato (30.0f, 6.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "CLIP").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "latin", "bright", "aggressive", "dirty", "wavetable", "velocity", "mod-wheel", "mpe", "mono" });

    b.add ("Lead", "Fried Lead", "A fried, buzzing lead: a detuned saw stack folded back on itself and then crushed, over a clean sine an octave down, each note's tail falling a semitone, for rage and phonk stabs. Play short stabs and let the tails sag, or hold notes for a slow fall; hard notes fold harder, and the mod wheel crushes it further. M1 tone, M2 fold, M3 length, M4 space.")
        .wave (A, "Saw", 0.0f, 0.6f).unison (A, 5, 0.2f, 0.7f, 0.9f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 3200.0f, 0.15f, 0.0f, 0.4f)
        .env (1, 0.001f, 0.35f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.5f))
        .env (2, 0.35f, 0.1f, 1.0f, 0.2f).envShape (2, 0.6f, 0.0f, 0.0f)
        .mod (M::Env3, pitch (A), -st (1.0f)).mod (M::Env3, pitch (B), -st (1.0f))
        .env (0, 0.002f, 0.7f, 0.55f, 0.18f)
        .mono (0.0f, false)
        .dist (DistType::Fold, 0.3f, 0.55f, 0.6f)
        .lofi (16000.0f, 7.0f, 0.05f, 0.0f, 0.55f, 0.45f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (1.5f, -1.5f, -3.0f, 350.0f, 150.0f, 5000.0f)
        .delay (Eighth, 0.3f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.2f, 200.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f).mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::ModWheel, pid::LofiBits, -0.25f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FOLD").mod (M::Macro2, pid::DistDrive, 0.2f).mod (M::Macro2, pid::DistLevel, -0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "trap", "gritty", "aggressive", "detuned", "unison", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Flip Lead", "A nasal, hard-tuned square lead that flicks into each note from a little above in 15 ms and never glides, its pulse narrowing as the note goes on, over a clean sine an octave down, for the flipped, pitched leads of jerk and digicore. Play quick, choppy lines one note at a time; hard notes drive it harder, and the mod wheel adds vibrato. M1 tone, M2 flick, M3 length, M4 space.")
        .wave (A, "Pulse Width", 0.5f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1).direct (B)
        .wave (C, "Saw", 0.0f, 0.2f).tune (C, 0, 0, -7.0f)
        .env (1, 0.0f, 0.015f, 0.0f, 0.01f).mod (M::Env2, pitch (A), st (2.0f)).mod (M::Env2, pitch (C), st (2.0f))
        .filter (0, FT::Formant, 1000.0f, 0.5f, 0.0f, 0.0f).morph (0, 1.0f)
        .env (2, 0.001f, 0.45f, 0.0f, 0.2f).mod (M::Env3, pos (A), -0.3f)
        .env (0, 0.001f, 0.5f, 0.8f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::Rectify, 0.2f, 0.4f, 0.6f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (1.0f, 0.0f, -3.5f, 1000.0f, 150.0f, 5000.0f)
        .delay (Sixteenth, 0.25f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.1f, 200.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .wheelVibrato (25.0f, 6.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.6f))
        .macro (1, "FLICK").mod (M::Macro2, envP (1, EnvP::Decay), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "experimental", "bright", "digital", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Sprayed Lead", "A splintering pulse lead: each note is sprayed into grains and now and then stutters into sixteenths, over a clean triangle an octave down, for digicore and glitchy rage leads. Play sparse lines and let the notes break up as they hold; hard notes are brighter, and the mod wheel sprays more grains. M1 tone, M2 splinter, M3 length, M4 space.")
        .wave (A, "Pulse Width", 0.55f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1)
        .lfoHz (1, LfoShape::triangle(), 0.35f, LfoMode::Trigger).mod (M::Lfo2, pos (A), 0.25f)
        .filter (0, FT::LP24, 3500.0f, 0.12f, 0.0f, 0.4f)
        .env (1, 0.001f, 0.4f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.002f, 0.8f, 0.7f, 0.15f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.3f, 0.5f, 0.6f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stutter (Sixteenth, 0.35f, 4, 0.2f, 0.0f, 0.8f)
        .grains (70.0f, 45.0f, 22.0f, 0.0f, 0.8f, 0.15f, 0.35f)
        .eq (1.5f, 0.0f, -3.0f, 1000.0f, 150.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, pid::GrainMix, 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SPLINTER").mod (M::Macro2, pid::StutChance, 0.5f).mod (M::Macro2, pid::GrainSpray, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::GrainFb, 0.4f)
        .tags ({ "hip-hop", "experimental", "glitchy", "digital", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Wail Lead", "A whooping, clipped lead whose pitch leaps three semitones up and down every eighth note, over a clean sine an octave down: the siren of a Brazilian funk transition, played as a line. Hold a note for the whoop, or play a slow line and let each note wail; hard notes clip harder, and the mod wheel opens the top. M1 tone, M2 clip, M3 length, M4 space.")
        .wave (A, "Tri to Saw", 0.8f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1)
        .lfo (0, LfoShape::square(), Eighth, LfoMode::Trigger).lfoSmooth (0, 0.25f)
        .mod (M::Lfo1, pitch (A), st (3.0f)).mod (M::Lfo1, pitch (B), st (3.0f))
        .filter (0, FT::LP24, 3000.0f, 0.15f, 0.0f, 0.4f)
        .env (0, 0.002f, 0.6f, 0.8f, 0.14f)
        .mono (0.0f, false)
        .dist (DistType::HardClip, 0.35f, 0.7f, 0.55f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (1.5f, 0.0f, -3.5f, 1000.0f, 150.0f, 5000.0f)
        .delay (QuarterD, 0.3f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.1f, 200.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, cut (0), oct (1.2f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "CLIP").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "latin", "bright", "aggressive", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Basses: mono, no reverb, a clean sine holding the floor under the drive
    // =========================================================================================
    b.add ("Bass", "Cone Rattle", "A sub driven so hard the speaker seems to rattle: a sine half-rectified into a buzz that bites hardest at the start of each note, with its attack pushed forward, while the clean sine underneath holds the floor, for phonk and Brazilian funk. Play it low and hard, one note at a time; hard notes rattle more, and the mod wheel opens the buzz. M1 tone, M2 rattle, M3 length, M4 sub.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.22f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (5.0f)).mod (M::Env2, pitch (B), st (5.0f))
        .filter (0, FT::LP24, 1100.0f, 0.1f, 0.0f, 0.4f)
        .env (2, 0.001f, 0.8f, 0.0f, 0.2f).mod (M::Env3, pid::DistDrive, 0.2f).mod (M::Env3, cut (0), oct (1.0f)).mod (M::Env3, pid::DistTone, 0.45f)
        .env (0, 0.001f, 1.4f, 0.65f, 0.16f)
        .mono (0.06f, true, true)
        .dist (DistType::Rectify, 0.33f, 0.6f, 0.5f)
        .transient (0.2f, 0.0f, 0.3f)
        .fxFirst ({ Fx::Tape, Fx::Transient, Fx::Distortion })
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .stereo (1.0f, 160.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "RATTLE").mod (M::Macro2, pid::DistDrive, 0.2f).mod (M::Macro2, pid::DistLevel, -0.06f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.1f)
        .tags ({ "hip-hop", "trap", "dirty", "aggressive", "sub", "deep", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Hammer Sub", "A very short, tuned sub that lands like a hammer: a quarter second of sine folded into a hard, clipped knock, with its attack pushed forward, for the pounding, clipped bass hits of Brazilian funk. Play it in rhythm on the notes of the line, as you would a kick; hard notes fold harder, and the mod wheel lengthens it. M1 tone, M2 fold, M3 length, M4 knock.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.45f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.025f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .env (2, 0.001f, 0.18f, 0.0f, 0.1f).mod (M::Env3, pid::DistDrive, 0.25f)
        .filter (0, FT::LP24, 2400.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.0005f, 0.25f, 0.0f, 0.08f).envShape (0, 0.0f, -0.2f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::SineFold, 0.4f, 0.6f, 0.6f)
        .transient (0.7f, -0.2f, 0.6f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .stereo (1.0f, 160.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.12f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FOLD").mod (M::Macro2, pid::DistDrive, 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.08f)
        .tags ({ "hip-hop", "latin", "punchy", "percussive", "sub", "short", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Gravel Bass", "A gravelly bass: a saw run through a resonant ladder high-pass and a low sample rate, so only its grinding upper half is heard, over a clean sine that skips the filters and holds the floor, for dark trap and phonk. Play it low, one note at a time, and overlap notes for a short slide; hard notes grind harder, and the mod wheel opens the high-pass. M1 tone, M2 gravel, M3 length, M4 sub.")
        .wave (A, "Saw", 0.0f, 0.7f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.85f).phase (B, 0.0f, 0.0f).direct (B)
        .filter (0, FT::LadderHP24, 160.0f, 0.35f, 0.4f, 0.6f)
        .env (2, 0.001f, 0.7f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (2.5f))
        .env (0, 0.001f, 1.2f, 0.65f, 0.15f)
        .mono (0.07f, true, true)
        .dist (DistType::Downsample, 0.35f, 0.45f, 0.55f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (1.0f, 0.0f, -4.0f, 1000.0f, 120.0f, 4500.0f)
        .stereo (1.0f, 160.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, cut (0), -oct (0.8f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "GRAVEL").mod (M::Macro2, pid::DistDrive, 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.1f)
        .tags ({ "hip-hop", "trap", "gritty", "dark", "digital", "sub", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Smoke Bass", "A smoky, saturated legato bass that slides: a sine and a soft triangle an octave up, pushed through tape and squeezed by a three-band compressor, for drift phonk. Overlap notes to slide between them over about an eighth of a second, and play them apart for clean steps; hard notes are brighter, the mod wheel adds a slow vibrato, and on an MPE controller you can bend a held note to slide by hand and slide up the key to open it. M1 tone, M2 smoke, M3 length, M4 sub.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.35f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .wave (C, "Clipped Sine", 0.5f, 0.2f).tune (C, 1, 7).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP24, 900.0f, 0.1f, 0.0f, 0.45f)
        .env (2, 0.001f, 0.6f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (1.5f))
        .env (0, 0.002f, 1.6f, 0.7f, 0.16f)
        .mono (0.12f, true, true)
        .dist (DistType::Tube, 0.3f, 0.5f, 0.6f)
        .tape (0.08f, 0.0f, 0.65f, 0.0f, 0.35f)
        .multiband (0.5f, 0.0f, 0.5f, 2.0f, 0.0f, -4.0f)
        .stereo (1.0f, 160.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .set (pid::MpeOn, 1.0f).mod (M::Slide, cut (0), oct (1.0f))
        .wheelVibrato (12.0f, 4.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SMOKE").mod (M::Macro2, pid::TapeSat, 0.3f).mod (M::Macro2, pid::MbDepth, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.1f)
        .tags ({ "hip-hop", "trap", "warm", "dirty", "sub", "deep", "dry", "wavetable", "velocity", "mod-wheel", "mpe", "glide", "mono" });

    // =========================================================================================
    // Plucks: metal tones for melodies
    // =========================================================================================
    b.add ("Pluck", "Clank Tone", "A short, clanging metal tone: two square waves a little under a fifth apart through a narrow band-pass and a rectifier, over a soft sine an octave down, its strike gone in about a tenth of a second and its ring soon after, for the clanging melodies of phonk. Play quick melodies in the middle and upper octaves; hard notes ring brighter. M1 tone, M2 clang, M3 length, M4 space.")
        .wave (A, "Square", 0.0f, 0.6f)
        .wave (B, "Square", 0.0f, 0.5f).tune (B, 0, 7, -20.0f)
        .wave (C, "Sine", 0.0f, 0.45f).tune (C, -1).toFilter2 (C)
        .filter (0, FT::BP24, 1400.0f, 0.35f, 0.0f, 0.8f)
        .filter (1, FT::LP12, 1200.0f, 0.05f, 0.0f, 0.5f).parallel()
        .env (2, 0.0005f, 0.3f, 0.0f, 0.1f).mod (M::Env3, cut (0), oct (0.8f))
        .env (0, 0.0005f, 0.3f, 0.0f, 0.1f).envShape (0, 0.0f, -0.2f, -0.4f)
        .dist (DistType::Rectify, 0.45f, 0.85f, 0.6f)
        .transient (-0.5f, 0.35f, 0.5f, 6.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (2.0f, 0.0f, -3.0f, 1000.0f, 150.0f, 5000.0f)
        .delay (Sixteenth, 0.3f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .fxFirst ({ Fx::Tape, Fx::Transient, Fx::Eq, Fx::Distortion })
        .mod (M::Velocity, cut (0), oct (0.6f)).mod (M::Velocity, pid::DistDrive, 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "CLANG").mod (M::Macro2, pid::DistDrive, 0.15f).mod (M::Macro2, pid::DistLevel, -0.06f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.07f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f)
        .tags ({ "hip-hop", "trap", "metallic", "plucky", "short", "percussive", "wavetable", "velocity" });

    b.add ("Pluck", "Rust Tone", "A dark, rusty clang: two square waves ring-modulated into a jangle, through a resonant ladder band-pass and a bit crusher, over a soft triangle an octave down, for the darker side of phonk melodies. Play slow, low melodies and let each note rattle out; hard notes open the band. M1 tone, M2 rust, M3 length, M4 space.")
        .wave (A, "Square", 0.0f, 0.65f)
        .wave (B, "Square", 0.0f, 0.0f).tune (B, 0, 7, 30.0f)
        .xmod (A, XmodMode::RM, XmodSrc::OscB, 0.55f)
        .wave (C, "Triangle", 0.0f, 0.5f).tune (C, -1).toFilter2 (C)
        .filter (0, FT::LadderBP12, 1200.0f, 0.55f, 0.2f, 0.8f)
        .filter (1, FT::LP12, 900.0f, 0.05f, 0.0f, 0.5f).parallel()
        .env (2, 0.0005f, 0.25f, 0.0f, 0.1f).mod (M::Env3, cut (0), oct (0.8f))
        .env (0, 0.0005f, 0.4f, 0.0f, 0.14f).envShape (0, 0.0f, -0.2f, -0.4f)
        .dist (DistType::Bitcrush, 0.35f, 0.45f, 0.55f)
        .transient (-0.5f, 0.35f, 0.5f, 6.0f)
        .tape (0.0f, 0.0f, 0.5f, 0.0f, 0.3f)
        .eq (2.0f, 0.0f, -3.5f, 1000.0f, 150.0f, 4500.0f)
        .delay (EighthT, 0.3f, 0.0f).delayTone (300.0f, 4500.0f)
        .stereo (1.0f, 200.0f)
        .fxFirst ({ Fx::Distortion, Fx::Transient, Fx::Eq, Fx::Tape })
        .mod (M::Velocity, cut (0), oct (0.6f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "RUST").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, xmodOf (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f)
        .tags ({ "hip-hop", "trap", "metallic", "dark", "gritty", "plucky", "wavetable", "velocity" });

    b.add ("Pluck", "Spark Tone", "A bright, brittle blip: a sine struck by a modulator at seven halves of its pitch, the strike gone in a few hundredths of a second, then shifted forty hertz off true so it shimmers, over a soft triangle, for the high melody tones of Brazilian funk. Play quick, high melodies; hard notes strike harder. M1 tone, M2 shift, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 10, -31.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .env (1, 0.0005f, 0.06f, 0.0f, 0.05f).mod (M::Env2, xmodOf (A), 0.35f)
        .wave (C, "Triangle", 0.0f, 0.4f)
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.0005f, 0.4f, 0.0f, 0.15f).envShape (0, 0.0f, -0.2f, -0.4f)
        .dist (DistType::SoftClip, 0.4f, 0.8f, 0.7f)
        .transient (-0.5f, 0.35f, 0.5f, 6.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .shifter (ShiftMode::Shift, 40.0f, 0.0f, 0.2f, 0.45f)
        .eq (2.0f, 0.0f, -3.0f, 1000.0f, 150.0f, 5000.0f)
        .delay (EighthD, 0.3f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .fxFirst ({ Fx::Tape, Fx::Transient, Fx::Shifter, Fx::Eq, Fx::Distortion })
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.12f)
        .macro (1, "SHIFT").mod (M::Macro2, pid::ShiftFreq, 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.07f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "latin", "bright", "metallic", "plucky", "fm", "wavetable", "velocity" });

    b.add ("Pluck", "Bent Can", "A hollow, clanky tone that bends down two semitones in the first sixtieth of a second of each hit, like a dented can, crushed, over a soft sine an octave down, for phonk and Brazilian funk percussion lines. Play it in rhythm as a tuned percussion part; hard notes crush harder. M1 tone, M2 crush, M3 length, M4 space.")
        .wave (A, "Odd Bloom", 0.6f, 0.6f)
        .wave (B, "Ring Metal", 0.3f, 0.3f).tune (B, 1, 5)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .env (1, 0.0f, 0.06f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (2.0f)).mod (M::Env2, pitch (B), st (2.0f)).mod (M::Env2, pitch (C), st (2.0f))
        .filter (0, FT::LP24, 2000.0f, 0.2f, 0.0f, 0.5f)
        .env (2, 0.0005f, 0.2f, 0.0f, 0.1f).mod (M::Env3, cut (0), oct (1.0f))
        .env (0, 0.0005f, 0.35f, 0.0f, 0.12f).envShape (0, 0.0f, -0.2f, -0.4f)
        .dist (DistType::Bitcrush, 0.4f, 0.5f, 0.4f)
        .transient (-0.5f, 0.35f, 0.5f, 9.0f)
        .tape (0.0f, 0.0f, 0.6f, 0.0f, 0.2f)
        .eq (2.0f, 0.0f, -8.0f, 1000.0f, 150.0f, 3500.0f)
        .delay (Sixteenth, 0.25f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .fxFirst ({ Fx::Distortion, Fx::Transient, Fx::Eq, Fx::Tape })
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "CRUSH").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "latin", "metallic", "hollow", "percussive", "wavetable", "velocity" });

    // =========================================================================================
    // Drums: on the factory drum samples, every key the same drum
    // =========================================================================================
    b.add ("Drums", "Clipped Kick", "A kick clipped so hard it squares off: the Kick sample and a sine underneath it, with a quick drop, driven toward a square wave, its ring cut short so it hits and gets out of the way, for phonk, rage and Brazilian funk. Every key plays the same drum; hard hits clip harder. M1 tone, M2 clip, M3 length, M4 sub.")
        .sample (A, "Kick", 1.0f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.75f).tune (B, -2, -3).fixedPitch (B).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.04f, 0.0f, 0.04f).mod (M::Env2, pitch (B), st (14.0f))
        .filter (0, FT::LP12, 12000.0f, 0.05f)
        .env (0, 0.0005f, 0.45f, 0.0f, 0.1f).envShape (0, 0.0f, -0.3f, -0.4f)
        .mono (0.0f, false).velocity (0.5f)
        .dist (DistType::HardClip, 0.6f, 1.0f, 0.8f)
        .transient (0.4f, -0.6f, 0.5f)
        .eq (2.0f, -2.0f, 0.0f, 400.0f, 80.0f, 5000.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), -oct (1.5f))
        .macro (1, "CLIP").mod (M::Macro2, pid::DistDrive, 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.15f)
        .tags ({ "hip-hop", "trap", "punchy", "aggressive", "dirty", "sample", "wavetable", "velocity" });

    b.add ("Drums", "Crushed Clap", "A clap crushed to six bits and squeezed hard by a three-band compressor, with a second clap a fourth lower underneath for body, for phonk, rage and Brazilian funk. Every key plays the same drum; hard hits are louder and brighter. M1 tone, M2 crush, M3 length, M4 room.")
        .sample (A, "Clap", 0.9f).fixedPitch (A)
        .sample (B, "Clap", 0.5f).tune (B, 0, -5).fixedPitch (B)
        .filter (0, FT::HP12, 140.0f, 0.05f)
        .env (0, 0.0005f, 0.5f, 0.0f, 0.12f)
        .mono (0.0f, false).velocity (0.5f)
        .dist (DistType::Tube, 0.45f, 0.9f, 0.7f)
        .transient (-0.2f, 1.0f, 0.5f, 9.0f)
        .lofi (22000.0f, 6.0f, 0.1f, 0.0f, 0.6f, 0.75f)
        .multiband (0.9f, 0.0f, 0.7f, 0.0f, 1.0f, -3.0f)
        .reverb (0.0f, 0.9f, 0.4f, 0.5f).reverbTone (200.0f, 6000.0f, 20.0f)
        .stereo (1.0f, 400.0f)
        .fxFirst ({ Fx::Lofi, Fx::Transient, Fx::Reverb, Fx::Multiband, Fx::Distortion })
        .mod (M::Velocity, cut (0), oct (0.4f))
        .macro (0, "TONE").mod (M::Macro1, pid::LofiTone, 0.3f)
        .macro (1, "CRUSH").mod (M::Macro2, pid::LofiBits, -0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.07f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "trap", "gritty", "digital", "punchy", "sample", "velocity" });

    b.add ("Drums", "Glass Knock", "A bottle knocked against a door: the Glass Hit sample seven semitones down, its attack pushed forward, over a short wooden knock underneath, for the knocking percussion of funk carioca. Every key plays the same drum; hard hits knock harder. M1 tone, M2 knock, M3 length, M4 room.")
        .sample (A, "Glass Hit", 0.85f).tune (A, 0, -7).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1, -5).fixedPitch (B).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (B), st (10.0f))
        .env (2, 0.0005f, 0.09f, 0.0f, 0.05f).mod (M::Env3, level (B), 0.3f)
        .filter (0, FT::LP12, 8000.0f, 0.05f)
        .env (0, 0.0005f, 0.35f, 0.0f, 0.12f)
        .mono (0.0f, false).velocity (0.5f)
        .dist (DistType::SoftClip, 0.5f, 0.85f, 0.6f)
        .transient (0.5f, -0.3f, 0.6f)
        .eq (2.0f, 0.0f, -2.5f, 1000.0f, 150.0f, 6000.0f)
        .reverb (0.0f, 0.8f, 0.35f, 0.5f).reverbTone (200.0f, 6000.0f, 20.0f)
        .fxFirst ({ Fx::Transient, Fx::Reverb, Fx::Eq, Fx::Distortion })
        .mod (M::Velocity, pid::TransAttack, 0.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), -oct (1.5f))
        .macro (1, "KNOCK").mod (M::Macro2, level (B), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "latin", "percussive", "glassy", "punchy", "sample", "wavetable", "velocity" });

    b.add ("Drums", "Burst Hat", "A closed hat at a low sample rate, gritty and tight, with a second hat an octave down under it for weight; turn M1 up and it bursts into 1/32 rolls that fade. Every key plays the same drum, and hard hits are brighter. M1 roll, M2 crush, M3 length, M4 room.")
        .sample (A, "Closed Hat", 1.0f).fixedPitch (A)
        .sample (B, "Closed Hat", 0.6f).tune (B, -1).fixedPitch (B)
        .filter (0, FT::LP12, 9000.0f, 0.05f)
        .env (0, 0.0005f, 0.22f, 0.0f, 0.06f)
        .mono (0.0f, false).velocity (0.5f)
        .dist (DistType::Downsample, 0.3f, 0.55f, 0.7f)
        .transient (-0.3f, 0.8f, 0.5f, 12.0f)
        .tape (0.0f, 0.0f, 1.0f, 0.0f, 0.2f)
        .stutter (ThirtySecond, 0.0f, 8, 0.15f, 0.0f, 1.0f)
        .eq (1.5f, 0.0f, -3.0f, 1000.0f, 200.0f, 7000.0f)
        .reverb (0.0f, 0.7f, 0.35f, 0.5f).reverbTone (250.0f, 7000.0f, 20.0f)
        .stereo (1.0f, 400.0f)
        .fxFirst ({ Fx::Distortion, Fx::Transient, Fx::Stutter, Fx::Reverb, Fx::Eq, Fx::Tape })
        .mod (M::Velocity, cut (0), oct (0.5f))
        .macro (0, "ROLL").mod (M::Macro1, pid::StutChance, 1.0f).mod (M::Macro1, pid::StutDecay, 0.6f).mod (M::Macro1, pid::StereoOut, -0.08f)
        .macro (1, "CRUSH").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.18f)
        .tags ({ "hip-hop", "trap", "rhythmic", "gritty", "short", "sample", "velocity" });

    // =========================================================================================
    // Chords
    // =========================================================================================
    b.add ("Chords", "Shred Chords", "Blown-out, shredded chords: a saw stack and a square thickened to seven voices, clipped hard and squeezed by a three-band compressor, over clean sines an octave down so the floor stays whole, short and stabbing, for minor chords in rage and phonk. Play short minor chord stabs, or hold them for a wall; hard chords are brighter, and aftertouch widens the stack. M1 tone, M2 shred, M3 length, M4 space.")
        .wave (A, "Saw", 0.0f, 0.5f).unison (A, 3, 0.15f, 0.7f, 0.9f)
        .wave (B, "Square", 0.0f, 0.4f).tune (B, 0, 0, 6.0f)
        .wave (C, "Sine", 0.0f, 0.45f).tune (C, -1)
        .filter (0, FT::LP24, 2200.0f, 0.15f, 0.0f, 0.35f)
        .env (1, 0.001f, 0.45f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.5f))
        .env (0, 0.002f, 0.6f, 0.45f, 0.25f)
        .hyper (0.7f, 0.35f, 7, 0.3f, 0.4f)
        .dist (DistType::HardClip, 0.4f, 0.55f, 0.5f)
        .fxFirst ({ Fx::Hyper, Fx::Distortion })
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (2.0f, -2.0f, -3.5f, 350.0f, 150.0f, 5000.0f)
        .multiband (0.5f, 0.0f, 0.5f, 1.0f, 0.0f, -4.0f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f)
        .stereo (1.2f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, pid::HyperDetune, 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SHRED").mod (M::Macro2, pid::DistDrive, 0.2f).mod (M::Macro2, pid::DistLevel, -0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f).mod (M::Macro3, envP (0, EnvP::Release), 0.08f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "hip-hop", "trap", "aggressive", "dirty", "wide", "detuned", "unison", "wavetable", "velocity", "aftertouch" });

    b.add ("Chords", "Static Chords", "Chords with a crackling static top, crushed to four bits at a six-kilohertz sample rate, over a clean, round low end of sines an octave down, gated on and off every sixteenth note by a square tremolo, for digicore and glitchy trap. Hold chords and let the gate chop them in time, or play them short; hard chords are brighter, and the mod wheel deepens the gate. M1 tone, M2 static, M3 length, M4 space.")
        .wave (A, "Dual Saw", 0.3f, 0.5f).unison (A, 2, 0.1f, 0.7f, 0.8f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 1, 0, -5.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .filter (0, FT::LP24, 2600.0f, 0.12f, 0.0f, 0.35f)
        .env (1, 0.001f, 0.5f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.002f, 0.8f, 0.7f, 0.25f)
        .lofi (6000.0f, 4.0f, 0.1f, 0.0f, 0.6f, 0.35f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .tremolo (Sixteenth, 0.7f, 1.0f, 0.0f)
        .eq (2.5f, -1.5f, -3.0f, 350.0f, 150.0f, 5000.0f)
        .multiband (0.25f, 0.0f, 0.5f, 2.0f, 0.0f, -3.0f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f)
        .stereo (1.2f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, pid::TremDepth, 0.25f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "STATIC").mod (M::Macro2, pid::LofiMix, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "hip-hop", "experimental", "glitchy", "digital", "rhythmic", "wavetable", "velocity", "mod-wheel", "unison" });

    // =========================================================================================
    // FX
    // =========================================================================================
    b.add ("FX", "Blackout Drop", "The mute before the drop: hold one key and the whole sound dives an octave and crushes down to nothing over one bar. Play it on the last bar before the drop and let go on the one. M1 tone, M2 crush, M3 length, M4 space.")
        .wave (A, "Saw", 0.0f, 0.55f).unison (A, 3, 0.15f, 0.7f, 0.8f)
        .wave (B, "Square", 0.0f, 0.3f).tune (B, -1)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .lfo (0, LfoShape::sawUp(), Bar1, LfoMode::OneShot)
        .modUni (M::Lfo1, pitch (A), -st (12.0f)).modUni (M::Lfo1, pitch (B), -st (12.0f)).modUni (M::Lfo1, pitch (C), -st (12.0f))
        .modUni (M::Lfo1, pid::LofiBits, -0.6f).modUni (M::Lfo1, pid::LofiRate, -0.35f).modUni (M::Lfo1, cut (0), -oct (3.0f))
        .filter (0, FT::LP24, 5000.0f, 0.15f, 0.0f, 0.3f)
        .env (0, 0.002f, 2.0f, 0.0f, 0.2f).envShape (0, 0.0f, 0.3f, -0.4f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.3f, 0.5f, 0.6f)
        .lofi (24000.0f, 12.0f, 0.1f, 0.0f, 0.6f, 0.8f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (1.5f, 0.0f, -3.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.0f, 1.5f, 0.6f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f)
        .stereo (1.2f, 200.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "CRUSH").mod (M::Macro2, pid::LofiMix, 0.2f).mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "trap", "dark", "digital", "wavetable" });

    b.add ("FX", "Blare Burst", "A blaring signal blast: a stack of detuned square waves that sags in pitch, clipped hard and fired three times in a row, for drops and transitions in Brazilian funk and phonk. Hit one key, or hold it to keep firing. M1 tone, M2 blare, M3 length, M4 space.")
        .wave (A, "Square", 0.0f, 0.55f).unison (A, 5, 0.3f, 0.7f, 0.9f)
        .wave (B, "Saw", 0.0f, 0.3f).tune (B, 0, 7)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .env (2, 0.25f, 0.1f, 1.0f, 0.1f).envShape (2, 0.6f, 0.0f, 0.0f)
        .mod (M::Env3, pitch (A), -st (2.0f)).mod (M::Env3, pitch (B), -st (2.0f)).mod (M::Env3, pitch (C), -st (2.0f))
        .filter (0, FT::LP24, 2800.0f, 0.15f, 0.0f, 0.3f)
        .env (0, 0.002f, 0.3f, 0.35f, 0.08f)
        .mono (0.0f, false)
        .dist (DistType::HardClip, 0.4f, 0.7f, 0.55f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stutter (Eighth, 1.0f, 3, 0.15f, 0.08f, 1.0f)
        .eq (1.5f, 0.0f, -3.5f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f)
        .stereo (1.2f, 200.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "BLARE").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pid::DistLevel, -0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "latin", "aggressive", "bright", "detuned", "unison", "wavetable" });

    b.add ("FX", "Engine Rev", "A revving engine you play with the mod wheel: a low, rectified saw and square that race up an octave and snarl brighter as the wheel rises, with a rough idle wobble, for the car sounds of drift phonk and automotivo. Hold one low note and ride the wheel. M1 tone, M2 growl, M3 length, M4 space.")
        .wave (A, "Saw", 0.0f, 0.6f).tune (A, -1)
        .wave (B, "Square", 0.0f, 0.35f).tune (B, -1, 0, 12.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -2)
        .mod (M::ModWheel, pitch (A), st (12.0f)).mod (M::ModWheel, pitch (B), st (12.0f)).mod (M::ModWheel, pitch (C), st (12.0f))
        .mod (M::ModWheel, cut (0), oct (2.0f)).mod (M::ModWheel, pid::DistDrive, 0.2f)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, pitch (A), st (0.4f)).mod (M::Lfo2, pitch (B), st (0.4f))
        .filter (0, FT::LP24, 700.0f, 0.2f, 0.2f, 0.3f)
        .env (0, 0.01f, 0.3f, 1.0f, 0.3f)
        .mono (0.15f, true, false)
        .dist (DistType::Rectify, 0.3f, 0.65f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (2.0f, 0.0f, -3.5f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "GROWL").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "hip-hop", "experimental", "dirty", "aggressive", "wavetable", "mod-wheel", "mono", "glide" });

    // =========================================================================================
    // Vocal
    // =========================================================================================
    b.add ("Vocal", "Chipmunk Shout", "A pitched-up shout: the Choir Ehh sample an octave up with its vowel pushed higher still, clipped hard with a punch at the front, over a soft triangle at the note for body, for the high chants of Brazilian funk and phonk. Play short shouts on the beat, or hold them; hard notes shout harder, and the mod wheel opens the top. M1 tone, M2 shout, M3 length, M4 space.")
        .sample (A, "Choir Ehh", 0.8f).tune (A, 1)
        .wave (B, "Triangle", 0.0f, 0.35f).toFilter2 (B)
        .filter (0, FT::LP12, 4500.0f, 0.1f, 0.0f, 0.3f)
        .filter (1, FT::LP12, 800.0f, 0.05f, 0.0f, 0.5f).parallel()
        .env (2, 0.001f, 0.4f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (0.8f))
        .env (0, 0.003f, 0.3f, 0.65f, 0.15f)
        .dist (DistType::HardClip, 0.35f, 0.6f, 0.55f)
        .transient (0.5f, 0.0f, 0.6f)
        .vowel (1.0f, 0.5f, 4.0f, 0.5f, 0.0f, 0.0f, 0.45f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (2.0f, 0.0f, -3.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.0f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SHOUT").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pid::DistLevel, -0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "hip-hop", "latin", "bright", "aggressive", "sample", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Sequences: rhythm on the held key, no tune
    // =========================================================================================
    b.add ("Sequence", "Choke Pattern", "The clanging metal tone in a running line of sixteenths on the key you hold: loud accents, softer ghost hits and choked, silent steps, set by the first step sequencer, for phonk and Brazilian funk. Hold a key and the pattern plays on that pitch; hold other keys to move it. M1 tone, M2 clang, M3 lets each hit ring into the next, M4 space.")
        .wave (A, "Square", 0.0f, 0.6f)
        .wave (B, "Square", 0.0f, 0.5f).tune (B, 0, 7, -20.0f)
        .wave (C, "Sine", 0.0f, 0.45f).tune (C, -1).toFilter2 (C)
        .filter (0, FT::BP24, 1400.0f, 0.35f, 0.0f, 0.8f)
        .filter (1, FT::LP12, 1200.0f, 0.05f, 0.0f, 0.5f).parallel()
        .lfo (1, heldHit (0.7f, 0.85f, 0.1f), Sixteenth, LfoMode::Trigger)
        .seq (0, { 1.0f, -0.3f, 0.2f, -1.0f, 0.5f, -0.3f, 1.0f, -1.0f, 0.2f, -0.3f, 0.8f, -1.0f, 0.4f, -1.0f, 0.2f, -0.3f }, Sixteenth, SeqMode::Trigger)
        .amp (0.0f).modUni (M::Lfo2, pid::AmpLevel, 1.0f, M::Seq1)
        .mod (M::Seq1, cut (0), oct (0.4f))
        .env (0, 0.0005f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::Rectify, 0.45f, 0.85f, 0.6f)
        .transient (-0.3f, 0.3f, 0.5f, 6.0f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (2.0f, 0.0f, -3.0f, 1000.0f, 150.0f, 5000.0f)
        .delay (Sixteenth, 0.3f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.0f, 200.0f)
        .fxFirst ({ Fx::Tape, Fx::Transient, Fx::Eq, Fx::Distortion })
        .mod (M::Velocity, cut (0), oct (0.5f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "CLANG").mod (M::Macro2, pid::DistDrive, 0.15f).mod (M::Macro2, pid::DistLevel, -0.06f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::AmpLevel, 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "trap", "metallic", "rhythmic", "sequencer", "wavetable", "velocity" });

    b.add ("Sequence", "Crusher Roll", "A held note rolling in sixteenth-note triplets that crush harder as they roll: every hit steps the bit depth down, from clean to crunched over a bar, over a clean sine an octave down, for builds in phonk and rage. Hold a key through a bar and let go when the roll should stop; hold other keys to move it. M1 tone, M2 crush, M3 lets each hit ring into the next, M4 space.")
        .wave (A, "Saw", 0.0f, 0.55f).unison (A, 2, 0.1f, 0.7f, 0.8f)
        .wave (B, "Square", 0.0f, 0.25f).tune (B, 0, 0, 7.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .filter (0, FT::LP24, 2800.0f, 0.15f, 0.0f, 0.4f)
        .lfo (1, heldHit (0.55f, 0.8f, 0.0f), SixteenthT, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo2, pid::AmpLevel, 1.0f)
        .seq (1, { -1.0f, -0.9f, -0.8f, -0.7f, -0.6f, -0.5f, -0.4f, -0.3f, -0.2f, -0.1f, 0.0f, 0.1f,
                   0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f, 1.0f, 1.0f, 1.0f }, SixteenthT, SeqMode::Trigger)
        .modUni (M::Seq2, pid::LofiBits, -0.6f).modUni (M::Seq2, pid::LofiRate, -0.3f)
        .env (0, 0.0005f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.4f, 0.8f, 0.6f)
        .transient (-0.3f, 0.3f, 0.5f, 6.0f)
        .lofi (24000.0f, 14.0f, 0.1f, 0.0f, 0.6f, 0.7f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .eq (2.0f, 0.0f, -3.5f, 1000.0f, 150.0f, 5000.0f)
        .delay (Sixteenth, 0.25f, 0.0f).delayTone (300.0f, 5000.0f)
        .stereo (1.2f, 200.0f)
        .fxFirst ({ Fx::Tape, Fx::Transient, Fx::Lofi, Fx::Eq, Fx::Distortion })
        .mod (M::Velocity, cut (0), oct (0.6f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "CRUSH").mod (M::Macro2, pid::LofiMix, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::AmpLevel, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "trap", "rhythmic", "digital", "glitchy", "sequencer", "unison", "wavetable", "velocity" });
}

} // namespace cnoidal::bank
