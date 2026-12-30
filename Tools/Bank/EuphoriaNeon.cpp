// Factory pack "Euphoria & Neon": trance and synthwave chords, breakdown and gated pads, plucks
// and leads. It is written to docs/preset-style-guide.md: every sound answers velocity and the mod
// wheel, almost half answer aftertouch (two are MPE), and none promises a real instrument (the
// muted-wah table plays a pad named for what it does). It also plays parts of the engine no sound
// used yet: the Muted Horn, Dual Formant and High Pass Sweep tables.
//
// The brief, one line per sound:
//   Chords   Future Wobble (detuned saws swelling in triplets), Midnight Drive (two drifting saws
//            under a slow filter swell, chorused), Hollow Bloom (odd harmonics blooming in on
//            every chord), Chrome Chords (a bright FM attack over a soft octave body), Drifting Poly
//            (each voice drifts a little out of tune), Vowel Chords (two formants moving, MPE)
//   Pads     Breakdown Rise (supersaws opening over two seconds), Gated Strobe (a sixteenth-note
//            gate from the step sequencer), Wah Swell (a muted wah opening slowly), Lifting Pad (a
//            high-pass sweep that thins the pad upward), Hyper Glow (a soft table spread by the
//            hyper effect), Jet Pad (a slow flanger sweep), Neon Haze (two layers swaying between
//            the speakers), Collision Glow (two solitons colliding, slowly), Air Saws (thin,
//            high-passed saws and air for the top of a mix)
//   Plucks   Neon Pluck (a chorused square), Chop Pluck (a vowel chopped short), Backward Pluck (a
//            swell cut off, like a reversed note), Pulse Pluck (a narrow pulse that differs each
//            note), Psy Squelch (a tight resonant snap), Stutter Pluck (a note that repeats itself
//            three times, fading)
//   Leads    Outrun Lead (a square over its octave saw, gliding), Laser Lead (falls two octaves
//            into every note), Riff Lead (bright at the front, sitting back when held), Twisted
//            Lead (an acid table twisting in triplets), Comb Lead (a comb filter tuned to the note,
//            MPE), Euphoria Lead (scooping supersaws with a hyper spread)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addEuphoriaNeon (Bank& b)
{
    b.pack ("Euphoria & Neon");

    // =========================================================================================
    // Chords
    // =========================================================================================
    b.add ("Chords", "Future Wobble", "Future bass chords: detuned saws over a square an octave up, swelling in triplets. The mod wheel adds a wobble of pitch to each swell; hard notes and aftertouch open the filter. M1 cutoff, M2 detune, M3 swell, M4 space.")
        .wave (A, "Saw").unison (A, 5, 0.25f, 0.75f, 0.9f)
        .wave (B, "Square", 0.0f, 0.4f).tune (B, 1)
        .filter (0, FT::LP12, 4500.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .lfo (0, LfoShape::sawUp(), EighthT, LfoMode::Trigger)
        .amp (0.35f).modUni (M::Lfo1, pid::AmpLevel, 0.65f, M::Macro3)
        .lfo (1, LfoShape::sine(), EighthT, LfoMode::Trigger)
        .mod (M::Lfo2, fine (A), ct (15.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (15.0f), M::ModWheel)
        .env (0, 0.005f, 1.0f, 0.9f, 0.3f)
        .reverb (0.25f, 2.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "DETUNE").mod (M::Macro2, detuneOf (A), 0.3f)
        .macro (2, "SWELL", 0.8f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "pop", "bright", "rhythmic", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Midnight Drive", "Synthwave chords: two saws drifting against each other under a filter that swells open behind every chord, through a deep chorus and a big room. Hard notes and aftertouch open it; the mod wheel adds vibrato. M1 cutoff, M2 slower swell, M3 chorus, M4 space.")
        .wave (A, "Analog Saw", 0.5f).unison (A, 2, 0.1f, 0.7f, 0.7f)
        .wave (B, "Analog Saw", 0.5f, 0.6f).tune (B, 0, 0, -9.0f)
        .filter (0, FT::LP24, 900.0f, 0.2f, 0.0f, 0.3f)
        .env (1, 0.6f, 1.2f, 0.5f, 0.6f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (1.2f))
        .wheelVibrato (15.0f, 5.0f)
        .env (0, 0.02f, 1.0f, 0.85f, 0.6f)
        .chorus (0.55f, 0.45f, 0.7f).reverb (0.3f, 3.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SWELL").mod (M::Macro2, envP (1, EnvP::Attack), 0.25f)
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "synthwave", "warm", "analog", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Hollow Bloom", "Trance chords that bloom: odd harmonics fill in over the first half second of every chord, hollow at first and full after, with a square an octave up. Hard notes bloom brighter; the mod wheel holds them open. M1 bloom, M2 bloom time, M3 cutoff, M4 space.")
        .wave (A, "Odd Bloom", 0.1f).unison (A, 2, 0.08f, 0.7f, 0.7f)
        .env (1, 0.4f, 0.8f, 0.6f, 0.5f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, pos (A), 0.15f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .wave (B, "Square", 0.0f, 0.3f).tune (B, 1)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.01f, 0.9f, 0.8f, 0.5f)
        .delay (EighthD, 0.3f, 0.15f).reverb (0.25f, 2.5f)
        .macro (0, "BLOOM").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "BLOOM TIME").mod (M::Macro2, envP (1, EnvP::Attack), 0.2f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "trance", "hollow", "evolving", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Chrome Chords", "Digital synthwave chords: a bright FM attack that rings off into a soft body of octave sines, in a chorus. Hard notes ring brighter; the mod wheel keeps the shine in the held chord. M1 shine, M2 body, M3 length, M4 space.")
        .wave (A, "FM 7-2", 0.15f)
        .env (1, 0.0f, 0.4f, 0.0f, 0.3f).mod (M::Env2, pos (A), 0.5f, M::Velocity)
        .mod (M::Velocity, pos (A), 0.1f)
        .mod (M::ModWheel, pos (A), 0.3f)
        .wave (B, "Sine Octaves", 0.3f, 0.5f)
        .filter (0, FT::LP12, 6000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.002f, 1.5f, 0.4f, 0.6f)
        .chorus (0.35f, 0.6f, 0.4f).reverb (0.3f, 3.0f)
        .macro (0, "SHINE").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "BODY").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "synthwave", "glassy", "digital", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Drifting Poly", "Chords from an old polysynth whose voices each drift a little out of tune: a square and a saw under a low-pass that opens on every chord. The mod wheel makes the drift faster; hard notes open the filter. M1 drift, M2 cutoff, M3 length, M4 chorus.")
        .wave (A, "Analog Square", 0.5f)
        .wave (B, "Analog Saw", 0.5f, 0.6f).tune (B, 0, 0, 5.0f)
        .lfoHz (0, LfoShape::sine(), 0.5f, LfoMode::Trigger).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (8.0f)).mod (M::Lfo1, fine (B), ct (14.0f), M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.5f)
        .filter (0, FT::LP24, 1600.0f, 0.15f, 0.0f, 0.3f)
        .env (1, 0.003f, 0.5f, 0.4f, 0.4f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.005f, 1.0f, 0.8f, 0.5f)
        .chorus (0.3f, 0.5f, 0.4f).reverb (0.2f, 2.0f)
        .macro (0, "DRIFT", 0.5f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "CHORUS").mod (M::Macro4, pid::ChorusDepth, 0.4f)
        .tags ({ "synthwave", "vintage", "warm", "analog", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Vowel Chords", "Chords that sound sung: two formant peaks moving toward each other, drifting slowly. MPE: sliding up a key moves that note's vowel and pressing opens it. On an ordinary keyboard the mod wheel moves the vowel and aftertouch opens it. M1 vowel, M2 drift speed, M3 bright, M4 space.")
        .wave (A, "Dual Formant", 0.3f).unison (A, 3, 0.1f, 0.7f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.3f)
        .set (pid::MpeOn, 1.0f)
        .lfoHz (0, LfoShape::sine(), 0.2f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.1f)
        .mod (M::Slide, pos (A), 0.4f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.03f, 1.0f, 0.85f, 0.5f)
        .chorus (0.3f, 0.5f, 0.4f).reverb (0.3f, 3.0f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "DRIFT").mod (M::Macro2, lfoRate (0), rateX2 * 3.0f)
        .macro (2, "BRIGHT").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "pop", "dreamy", "unison", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity" });

    // =========================================================================================
    // Pads
    // =========================================================================================
    b.add ("Pad", "Breakdown Rise", "A trance breakdown pad: wide saws and their octave under a low-pass that opens over two seconds, the resonance rising with it. Hard notes open it further; the mod wheel opens it at once. M1 rise time, M2 resonance, M3 detune, M4 space.")
        .wave (A, "Saw").unison (A, 7, 0.3f, 0.75f, 1.0f)
        .wave (B, "Saw", 0.0f, 0.35f).tune (B, 1).unison (B, 3, 0.25f)
        .filter (0, FT::LP24, 300.0f, 0.3f, 0.0f, 0.3f)
        .env (1, 2.5f, 0.0f, 1.0f, 1.0f).mod (M::Env2, cut (0), oct (5.0f), M::Velocity)
        .mod (M::Env2, reso (0), 0.25f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::ModWheel, cut (0), oct (3.0f))
        .env (0, 0.01f, 1.0f, 1.0f, 0.8f)
        .delay (EighthD, 0.35f, 0.18f).reverb (0.3f, 4.0f)
        .macro (0, "RISE TIME").mod (M::Macro1, envP (1, EnvP::Attack), 0.2f)
        .macro (1, "RES").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "trance", "bright", "evolving", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Gated Strobe", "Hold a chord: the step sequencer gates a pulse and saw pad in sixteenths, in a three-three-two pattern. The mod wheel softens the gate's edges; hard notes open the filter. M1 cutoff, M2 soften, M3 width, M4 echo.")
        .wave (A, "Pulse Width", 0.4f).unison (A, 3, 0.15f, 0.75f, 0.9f)
        .wave (B, "Analog Saw", 0.5f, 0.5f).tune (B, 1)
        .seq (0, { 1, -1, -1, 1, -1, -1, 1, -1, 1, -1, -1, 1, -1, -1, 1, 1 }, Sixteenth, SeqMode::Trigger)
        .amp (0.5f).modBi (M::Seq1, pid::AmpLevel, 0.5f)
        .q (0, SeqP::Glide, 0.1f)
        .mod (M::ModWheel, seqParam (0, SeqP::Glide), 0.5f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.01f, 1.0f, 1.0f, 0.4f)
        .delay (EighthD, 0.35f, 0.2f).reverb (0.25f, 3.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SOFTEN").mod (M::Macro2, seqParam (0, SeqP::Glide), 0.4f)
        .macro (2, "WIDTH").mod (M::Macro3, pos (A), 0.4f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "trance", "rhythmic", "sequencer", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Wah Swell", "A slow, nasal pad: a muted wah that opens over the first second of every chord and closes a little as it holds. Aftertouch and the mod wheel open the wah; hard notes start it wider. M1 wah, M2 swell time, M3 detune, M4 space.")
        .wave (A, "Muted Horn", 0.1f).unison (A, 3, 0.12f, 0.7f, 0.8f)
        .wave (B, "Triangle", 0.0f, 0.3f)
        .env (1, 1.2f, 1.5f, 0.6f, 1.0f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Aftertouch, pos (A), 0.3f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .mod (M::Velocity, pos (A), 0.1f)
        .env (0, 0.5f, 1.0f, 0.9f, 1.2f)
        .chorus (0.35f, 0.4f, 0.5f).reverb (0.35f, 4.0f)
        .macro (0, "WAH").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "SWELL").mod (M::Macro2, envP (1, EnvP::Attack), 0.2f)
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "synthwave", "warm", "hollow", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Lifting Pad", "A pad that lifts: a built-in high-pass sweeps up through the wide saws over three seconds, so the chord thins and rises, with a quiet sine keeping the root. The mod wheel lifts it at once; hard notes are brighter. M1 lift, M2 lift time, M3 root, M4 space.")
        .wave (A, "High Pass Sweep", 0.0f).unison (A, 5, 0.2f, 0.75f, 1.0f)
        .env (1, 3.0f, 0.0f, 1.0f, 1.5f).mod (M::Env2, pos (A), 0.6f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .wave (B, "Sine", 0.0f, 0.15f)
        .filter (0, FT::LP12, 8000.0f, 0.1f, 0.0f, 0.2f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.6f, 1.0f, 1.0f, 1.5f)
        .delay (QuarterD, 0.4f, 0.15f).reverb (0.4f, 5.0f)
        .macro (0, "LIFT").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "LIFT TIME").mod (M::Macro2, envP (1, EnvP::Attack), 0.2f)
        .macro (2, "ROOT").mod (M::Macro3, level (B), 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "trance", "airy", "evolving", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Hyper Glow", "A soft, glowing pad: a tilted spectral table and a sine an octave up, spread very wide by the hyper effect. The mod wheel tilts it brighter, aftertouch opens it, hard notes start brighter. M1 tilt, M2 spread, M3 cutoff, M4 space.")
        .wave (A, "Spectral Tilt", 0.55f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 1)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (0.5f))
        .env (0, 0.8f, 1.0f, 0.9f, 2.0f)
        .hyper (0.6f, 0.4f, 6, 0.4f, 0.5f)
        .reverb (0.4f, 5.0f)
        .macro (0, "TILT").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SPREAD").mod (M::Macro2, pid::HyperDetune, 0.4f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "dreamy", "wide", "lush", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Jet Pad", "An 80s jet sweep: saws over a square an octave down through a slow, deep flanger with a lot of feedback. The mod wheel speeds the sweep; hard notes open the filter. M1 cutoff, M2 sweep, M3 depth, M4 space.")
        .wave (A, "Analog Saw", 0.5f).unison (A, 3, 0.12f, 0.7f, 0.8f)
        .wave (B, "Square", 0.0f, 0.35f).tune (B, -1)
        .filter (0, FT::LP24, 2500.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.3f, 1.0f, 0.9f, 1.2f)
        .flanger (0.6f, 0.12f, 0.8f, 0.7f, 0.6f)
        .mod (M::ModWheel, pid::FlangerRate, 0.3f)
        .reverb (0.3f, 3.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SWEEP").mod (M::Macro2, pid::FlangerFb, 0.2f)
        .macro (2, "DEPTH").mod (M::Macro3, pid::FlangerDepth, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "synthwave", "vintage", "analog", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pad", "Neon Haze", "A synthwave pad whose two layers, a square and a saw, sway slowly between the speakers in opposite directions every two beats. The mod wheel opens it, aftertouch opens it more, hard notes start brighter. M1 cutoff, M2 sway, M3 chorus, M4 space.")
        .wave (A, "Analog Square", 0.4f).unison (A, 2, 0.08f, 0.7f, 0.6f)
        .wave (B, "Analog Saw", 0.5f, 0.6f).tune (B, 0, 0, 7.0f)
        .lfo (0, LfoShape::sine(), Half, LfoMode::Free).mod (M::Lfo1, panOf (A), 0.7f, M::Macro2)
        .lfo (1, LfoShape::sine(), Half, LfoMode::Free).lfoPhase (1, 0.5f).mod (M::Lfo2, panOf (B), 0.7f, M::Macro2)
        .filter (0, FT::LP12, 1500.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .env (0, 0.4f, 1.0f, 0.9f, 1.2f)
        .chorus (0.3f, 0.4f, 0.5f).reverb (0.35f, 4.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SWAY", 0.7f)
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "synthwave", "wide", "warm", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Collision Glow", "A slowly changing pad from the soliton-collision table: two crests meet and pass through each other, very slowly, with a sine an octave up. The mod wheel speeds the collision; aftertouch and hard notes open it. M1 collide, M2 speed, M3 cutoff, M4 space.")
        .wave (A, "Soliton Collision", 0.2f).unison (A, 3, 0.1f, 0.7f, 0.8f)
        .lfoHz (0, LfoShape::triangle(), 0.05f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.4f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 3.0f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 1)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.2f))
        .mod (M::Velocity, cut (0), oct (0.5f))
        .env (0, 1.0f, 1.0f, 0.9f, 2.0f)
        .delay (QuarterD, 0.4f, 0.15f).reverb (0.45f, 6.0f)
        .macro (0, "COLLIDE").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2 * 2.0f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "cnoidal", "evolving", "dreamy", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Air Saws", "Thin, airy saws for the top of a trance mix: wide and high-passed, with a breath of noise on top. The mod wheel brings the body back down; aftertouch adds air; hard notes are a little brighter. M1 body, M2 air, M3 detune, M4 space.")
        .wave (A, "Saw").unison (A, 7, 0.35f, 0.75f, 1.0f)
        .noise (NoiseType::White, 0.06f, 0.5f)
        .filter (0, FT::HP12, 700.0f, 0.1f, 0.0f, 0.3f)
        .filter (1, FT::LP12, 9000.0f, 0.1f)
        .mod (M::ModWheel, cut (0), -oct (1.5f))
        .mod (M::Aftertouch, pid::NoiseLevel, 0.1f)
        .mod (M::Velocity, cut (1), oct (0.5f))
        .env (0, 0.5f, 1.0f, 0.9f, 1.5f)
        .reverb (0.4f, 4.5f)
        .macro (0, "BODY").mod (M::Macro1, cut (0), -oct (2.0f))
        .macro (1, "AIR").mod (M::Macro2, pid::NoiseLevel, 0.15f)
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "trance", "airy", "bright", "wide", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Plucks
    // =========================================================================================
    b.add ("Pluck", "Neon Pluck", "A warm synthwave pluck: a square and its octave through a resonant low-pass that snaps shut, in a deep chorus with an echo. Hard notes are brighter; the mod wheel lets the filter stay open longer. M1 cutoff, M2 decay, M3 chorus, M4 echo.")
        .wave (A, "Analog Square", 0.5f)
        .wave (B, "Square", 0.0f, 0.2f).tune (B, 1)
        .filter (0, FT::LP24, 1500.0f, 0.25f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.2f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (2.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, envP (1, EnvP::Decay), 0.15f)
        .env (0, 0.001f, 0.5f, 0.0f, 0.35f)
        .chorus (0.5f, 0.5f, 0.7f).delay (EighthD, 0.3f, 0.2f).reverb (0.2f, 2.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "DECAY").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f).mod (M::Macro2, envP (1, EnvP::Decay), 0.1f)
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.3f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "synthwave", "warm", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Chop Pluck", "A chopped vowel for future bass and pop: the vowel table runs from a closed to an open mouth in a tenth of a second, with a little drop of pitch. Hard notes open the mouth wider; the mod wheel changes the vowel. M1 vowel, M2 length, M3 echo, M4 space.")
        .wave (A, "Vowels", 0.6f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).modUni (M::Env2, pos (A), -0.4f)
        .mod (M::Velocity, pos (A), 0.15f)
        .mod (M::ModWheel, pos (A), 0.3f)
        .env (2, 0.0f, 0.08f, 0.0f, 0.05f).mod (M::Env3, pitch (A), st (1.0f))
        .filter (0, FT::LP12, 6000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.001f, 0.25f, 0.0f, 0.15f)
        .delay (EighthD, 0.3f, 0.18f).reverb (0.2f, 2.0f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "pop", "plucky", "short", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Backward Pluck", "A note played backwards: detuned saws swell in over a third of a second, opening as they come, then stop dead, leaving only the room. Hard notes open further; the mod wheel makes the swell longer. M1 swell time, M2 cutoff, M3 detune, M4 space.")
        .wave (A, "Saw").unison (A, 3, 0.15f, 0.75f, 0.8f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.3f, 0.03f, 0.0f, 0.03f).envShape (1, 0.6f, 0.0f, 0.0f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.3f, 0.03f, 0.0f, 0.03f).envShape (0, 0.6f, 0.0f, 0.0f)
        .mod (M::ModWheel, envP (0, EnvP::Attack), 0.15f)
        .reverb (0.3f, 2.0f)
        .macro (0, "SWELL").mod (M::Macro1, envP (0, EnvP::Attack), 0.15f).mod (M::Macro1, envP (1, EnvP::Attack), 0.15f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "DETUNE").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "pop", "experimental", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Pulse Pluck", "A narrow pulse pluck whose width wanders slowly by itself, so no two notes are quite alike, into a ping-pong echo. Hard notes are brighter; the mod wheel makes the width wander faster. M1 width, M2 cutoff, M3 decay, M4 echo.")
        .wave (A, "Pulse Width", 0.2f)
        .lfoHz (0, LfoShape::triangle(), 0.3f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.25f)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 3.0f)
        .filter (0, FT::LP24, 2500.0f, 0.15f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.25f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.35f, 0.0f, 0.3f)
        .delay (Eighth, 0.4f, 0.22f)
        .macro (0, "WIDTH").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "synthwave", "thin", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Psy Squelch", "A tight psytrance pluck: a resonant saw table through a driven ladder that snaps shut in a few hundredths of a second, with a triplet echo. Hard notes snap from higher; the mod wheel adds resonance. M1 cutoff, M2 snap, M3 resonance, M4 echo.")
        .wave (A, "Resonant Saw", 0.4f)
        .filter (0, FT::LadderLP24, 700.0f, 0.7f, 0.3f, 0.6f)
        .env (1, 0.0f, 0.06f, 0.0f, 0.05f).mod (M::Env2, cut (0), oct (3.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, reso (0), 0.2f)
        .env (0, 0.001f, 0.15f, 0.0f, 0.1f)
        .delay (SixteenthT, 0.35f, 0.2f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SNAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.1f)
        .macro (2, "RES").mod (M::Macro3, reso (0), 0.2f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayFb, 0.3f)
        .tags ({ "trance", "short", "dirty", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Stutter Pluck", "A pluck that repeats itself: the step sequencer plays each note three more times in sixteenths, each quieter, then stops. Hard notes are brighter; the mod wheel smooths the repeats together. M1 cutoff, M2 smooth, M3 decay, M4 space.")
        .wave (A, "Saw").unison (A, 2, 0.1f, 0.7f, 0.7f)
        .wave (B, "Square", 0.0f, 0.4f).tune (B, 1)
        .filter (0, FT::LP24, 2200.0f, 0.2f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.25f, 0.1f, 0.2f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.6f, 0.0f, 0.2f)
        .seq (0, { 1, -1, 0.6f, -1, 0.2f, -1, -0.3f, -1 }, Sixteenth, SeqMode::OneShot)
        .amp (0.5f).modBi (M::Seq1, pid::AmpLevel, 0.5f)
        .mod (M::ModWheel, seqParam (0, SeqP::Glide), 0.5f)
        .reverb (0.2f, 2.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SMOOTH").mod (M::Macro2, seqParam (0, SeqP::Glide), 0.4f)
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "trance", "rhythmic", "plucky", "sequencer", "unison", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Leads
    // =========================================================================================
    b.add ("Lead", "Outrun Lead", "A synthwave lead: a square over a saw an octave down, gliding between overlapping notes, in a chorus with a dotted echo. The mod wheel adds vibrato, aftertouch opens the filter, hard notes are brighter. M1 cutoff, M2 octave, M3 chorus, M4 echo.")
        .wave (A, "Analog Square", 0.5f, 0.7f)
        .wave (B, "Analog Saw", 0.5f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 2600.0f, 0.2f, 0.0f, 0.5f)
        .env (1, 0.005f, 0.4f, 0.4f, 0.3f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .wheelVibrato (20.0f, 5.5f)
        .env (0, 0.005f, 0.5f, 0.9f, 0.3f)
        .mono (0.08f)
        .chorus (0.3f, 0.5f, 0.4f).delay (QuarterD, 0.35f, 0.2f).reverb (0.2f, 2.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "OCTAVE").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "synthwave", "warm", "analog", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Lead", "Laser Lead", "A lead that falls into every note from two octaves up, faster than the ear can follow, so each note starts with a zap. Hard notes zap from higher; the mod wheel slows the fall. M1 zap, M2 cutoff, M3 octave, M4 echo.")
        .wave (A, "Square", 0.0f, 0.8f)
        .wave (B, "Saw", 0.0f, 0.5f).tune (B, 0, 0, 8.0f)
        .env (1, 0.0f, 0.07f, 0.0f, 0.05f)
        .mod (M::Env2, pitch (A), st (24.0f), M::Velocity).mod (M::Env2, pitch (B), st (24.0f), M::Velocity)
        .mod (M::ModWheel, envP (1, EnvP::Decay), 0.15f)
        .filter (0, FT::LP24, 4000.0f, 0.2f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.002f, 0.4f, 0.8f, 0.2f)
        .mono (0.0f, false)
        .delay (Eighth, 0.4f, 0.25f).reverb (0.2f, 2.0f)
        .macro (0, "ZAP").mod (M::Macro1, envP (1, EnvP::Decay), 0.12f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "OCTAVE").mod (M::Macro3, pitch (B), st (12.0f))
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "synthwave", "electro", "bright", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Riff Lead", "A trance riff lead: saws over a square an octave down, bright for an instant and then sitting back, so fast riffs sparkle and held notes stay out of the way. The mod wheel holds the notes up; hard notes are brighter. M1 cutoff, M2 snap, M3 sustain, M4 echo.")
        .wave (A, "Saw").unison (A, 3, 0.12f, 0.7f, 0.7f)
        .wave (B, "Square", 0.0f, 0.4f).tune (B, -1)
        .filter (0, FT::LP24, 1800.0f, 0.25f, 0.0f, 0.5f)
        .env (1, 0.001f, 0.2f, 0.2f, 0.2f).mod (M::Env2, cut (0), oct (2.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.25f, 0.35f, 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Sustain), 0.4f)
        .mono (0.0f, false)
        .delay (EighthD, 0.35f, 0.22f).reverb (0.25f, 2.5f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SNAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "SUSTAIN").mod (M::Macro3, envP (0, EnvP::Sustain), 0.4f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "trance", "plucky", "bright", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Twisted Lead", "A psytrance lead: the acid table twisting in sixteenth triplets through a driven resonant ladder and a phaser. Aftertouch sharpens the resonance; the mod wheel pushes the twist brighter; hard notes snap open. M1 twist, M2 resonance, M3 cutoff, M4 phaser.")
        .wave (A, "Acid", 0.4f)
        .lfo (0, LfoShape::triangle(), SixteenthT, LfoMode::Trigger).mod (M::Lfo1, pos (A), 0.25f, M::Macro1)
        .mod (M::ModWheel, pos (A), 0.3f)
        .wave (B, "Saw", 0.0f, 0.3f).tune (B, -1)
        .filter (0, FT::LadderLP24, 1400.0f, 0.55f, 0.25f, 0.8f)
        .env (1, 0.0f, 0.2f, 0.2f, 0.2f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, reso (0), 0.2f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .phaser (0.3f, 0.8f, 0.6f, 1200.0f, 0.5f)
        .env (0, 0.003f, 0.4f, 0.85f, 0.2f)
        .mono (0.05f)
        .macro (0, "TWIST", 0.7f)
        .macro (1, "RES").mod (M::Macro2, reso (0), 0.2f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "PHASER").mod (M::Macro4, pid::PhaserMix, 0.4f)
        .tags ({ "trance", "dirty", "rhythmic", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Lead", "Comb Lead", "A metallic, flanged lead: saws through a comb filter tuned an octave above each note. MPE: sliding up a key retunes its comb and pressing makes it ring. On an ordinary keyboard the mod wheel retunes it and aftertouch rings. M1 tune, M2 ring, M3 tone, M4 echo.")
        .wave (A, "Saw").unison (A, 2, 0.06f, 0.7f, 0.5f)
        .set (pid::MpeOn, 1.0f)
        .filter (0, FT::CombPlus, 523.25f, 0.8f, 0.0f, 1.0f)
        .filter (1, FT::LP24, 5000.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Slide, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .mod (M::Aftertouch, reso (0), 0.15f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .env (0, 0.004f, 0.4f, 0.85f, 0.25f)
        .mono (0.06f)
        .delay (EighthD, 0.3f, 0.18f).reverb (0.2f, 2.5f)
        .macro (0, "TUNE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "RING").mod (M::Macro2, reso (0), 0.15f)
        .macro (2, "TONE").mod (M::Macro3, cut (1), -oct (2.0f))
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "synthwave", "metallic", "unison", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity" });

    b.add ("Lead", "Euphoria Lead", "An uplifting trance lead: wide saws that scoop up into each note, spread further by the hyper effect, into a long echo and hall. The mod wheel adds vibrato, aftertouch brings in a sine an octave up, hard notes scoop deeper. M1 scoop, M2 detune, M3 cutoff, M4 hall.")
        .wave (A, "Saw").unison (A, 5, 0.22f, 0.75f, 0.9f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1)
        .mod (M::Aftertouch, level (B), 0.4f)
        .env (2, 0.0f, 0.12f, 0.0f, 0.1f)
        .modUni (M::Env3, pitch (A), -st (2.0f), M::Velocity).modUni (M::Env3, pitch (B), -st (2.0f), M::Velocity)
        .filter (0, FT::LP24, 5500.0f, 0.15f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (0.7f))
        .wheelVibrato (25.0f, 5.8f)
        .env (0, 0.005f, 0.5f, 0.9f, 0.35f)
        .mono (0.1f)
        .hyper (0.35f, 0.25f, 4, 0.3f)
        .delay (EighthD, 0.4f, 0.25f).reverb (0.35f, 4.0f)
        .macro (0, "SCOOP").mod (M::Macro1, envP (2, EnvP::Decay), 0.1f)
        .macro (1, "DETUNE").mod (M::Macro2, detuneOf (A), 0.3f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "HALL").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "trance", "bright", "lush", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });
}

} // namespace cnoidal::bank
