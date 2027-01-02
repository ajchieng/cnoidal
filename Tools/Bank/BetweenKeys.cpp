// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Between the Keys": pack 16 of docs/presets-500-plan.md. Just intonation and the
// harmonic series, tunings other than twelve equal steps (Bohlen-Pierce, 7, 19 and 31 equal steps,
// an overtone scale, a five-step scale from septimal ratios), minimalism, new age, environmental
// and spectral music. Every sound is held to the solid, polished and novelty checks of the plan as
// well as the style guide.
//
// Pure without being small. Just intervals lock into one clear tone, which is easily thin, so every
// sound keeps a body layer under its intervals (a sine or triangle at the root or an octave down),
// warmth from the Tape effect, a mono low end and little or no reverb (M4 brings the space). Chords
// and pads speak at once and stop within a second and a half; the drones within two and a half.
// Macros follow R8: M1 tone, M2 character, M3 time, M4 space.
//
// How the pure intervals are made. A sound that plays a just chord from one key tunes its
// oscillators in cents: a 5:4 third is 386.31 cents (4 semitones, -13.69 cents), a 6:5 third 315.64
// (3, +15.64), a 3:2 fifth 701.96 (7, +1.96), a 7:4 seventh 968.83 (10, -31.17), an 11:9 neutral
// third 347.41 (3, +47.41). Those sounds play in the Mono voice mode: one key is already a chord, and
// several held keys would smear the pure chords into a cluster, so the newest key plays. The five
// marked (T) in the plan carry a tuning instead (docs/design-preset-tuning.md): Bohlen-Pierce and 19
// equal steps from the tuning menu, and three written out here, laid on the white keys (seven
// steps) or on the five keys C D E G A (five steps) so an octave on the keyboard stays an octave.
//
// The slow drift of the polish recipe (drift() in PresetBuilder.h) moves oscillators A and B two
// cents apart. In the just sounds those two are laid out so that their partials barely meet (a sine
// body, a triangle, partials that share no harmonic), so the chords stay all but beatless.
//
// Material: Harmonic Stack and Just Major Chords stand in for the Just Stack table (Dub Chambers
// builds it) and Undertone Pad for the Undertones table (Body & Voice); each is built here on
// oscillators tuned in cents until those tables are in the bank.
//
// The brief, one line per sound (role, then what is new):
//   Pad      Harmonic Stack (partials 4:5:6:7 from one key), Undertone Pad (the fourth to sixth
//            undertones below the key), Crystal Air Pad (the new-age role, close and dry), Comma Drift
//            (Env 4 lifts the upper voice a comma and back over 30 s), Tritave Pad (Bohlen-Pierce on
//            odd harmonics), Seven Tone Pad (seven equal steps on the white keys)
//   Texture  Septimal Drone (root, 3:2 and 7:4), Beating Sines (two sines beating, one through
//            each of two parallel filters panned apart, the wheel setting the rate), Harmonic Wind
//            (noise through a comb and the Resonator tuned to a pure chord)
//   Bells    Partial Bell (partials 8 to 16 of the tone an octave below, FM-spread, each fading in
//            its own time on Env 3 and Env 4), Courtyard Tone (the environmental-music role: a soft
//            7:2 FM tone in a short room), Spectral Chime (Partial Scatter, thinning from the top)
//   Lead     Harmonized Breath (Pitch at a pure fifth above and a pure fourth below), Harmonic
//            Leap (the wheel climbs the harmonics of Overtones and Sine Octaves), Nineteen Lead (19
//            equal steps)
//   Chords   Just Major Chords (4:5:6), Just Minor Chords (10:12:15), Neutral Third Chords (root,
//            11:9, 3:2)
//   Pluck    Uneven Pluck (the overtone scale, harmonics 8 to 14, on the white keys), Five Step
//            Pluck (8/7, 21/16, 3/2, 7/4 on C D E G A), Pure Pluck (a 3:2 dyad from one key)
//   Sequence Drifting Pulse (a synced pulse against a free one 0.5 % faster), Microstep Pattern
//            (S1 steps the pitch in 31-equal steps, S2 the gate)
//   Arp      Overtone Climb (S1 per note through harmonics 1 to 5), Spectral Arp (S1 steps the
//            Spectral shift through pure intervals)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // Seven equal steps to the octave, and the overtone scale (harmonics 8 to 14 of the key, the
    // octave at 16), each played on the white keys from middle C up (the black keys are silent).
    const char* const kSevenEqual =
        "! Cnoidal\nSeven equal steps to the octave\n 7\n!\n"
        " 171.42857\n 342.85714\n 514.28571\n 685.71429\n 857.14286\n 1028.57143\n 2/1\n";
    const char* const kOvertoneSeven =
        "! Cnoidal\nHarmonics 8 to 14 of the key, the octave at 16\n 7\n!\n"
        " 9/8\n 5/4\n 11/8\n 3/2\n 13/8\n 7/4\n 2/1\n";
    const char* const kWhiteKeys =
        "! Cnoidal\n! The white keys play the scale's seven notes, middle C its first; the black keys are silent.\n"
        "12\n0\n127\n60\n60\n261.6255653\n7\n!\n0\nx\n1\nx\n2\n3\nx\n4\nx\n5\nx\n6\n";

    // Five near-equal steps from septimal ratios (231 to 267 cents), played on C D E G A.
    const char* const kFiveStep =
        "! Cnoidal\nFive near-equal steps from septimal ratios\n 5\n!\n"
        " 8/7\n 21/16\n 3/2\n 7/4\n 2/1\n";
    const char* const kFiveKeys =
        "! Cnoidal\n! C D E G A play the scale's five notes, middle C its first; the other keys are silent.\n"
        "12\n0\n127\n60\n60\n261.6255653\n5\n!\n0\nx\n1\nx\n2\nx\nx\n3\nx\n4\nx\nx\n";
}

void addBetweenKeys (Bank& b)
{
    b.pack ("Between the Keys");

    // =========================================================================================
    // Pads: speak within 60 ms, hold while the key is down, stop within 1.5 s
    // =========================================================================================
    b.add ("Pad", "Harmonic Stack", "One key plays a pure seventh chord from the harmonic series: partials four, five, six and seven of the note (the root, a 5:4 third, a 3:2 fifth and a 7:4 seventh 969 cents up), with a soft partial an octave below, so the chord locks into one warm, beatless tone. Play one key at a time, low or in the middle, and let each chord ring; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 seventh, M3 time, M4 space; hard notes and the mod wheel bring in the eleventh and thirteenth harmonics, and aftertouch brings the seventh forward.")
        .wave (A, "Prime Partials", 0.0f, 0.62f).tune (A, -1)                              // partials 2, 4 and 6 (and a little 10)
        .wave (B, "Triangle", 0.0f, 0.44f).tune (B, 0, 4, -13.69f).pan (B, -0.3f)           // 5:4
        .wave (C, "Triangle", 0.0f, 0.38f).tune (C, 0, 10, -31.17f).pan (C, 0.3f)           // 7:4
        .filter (0, FT::LP12, 2600.0f, 0.1f, 0.0f, 0.4f)
        .env (1, 0.0f, 1.1f, 0.0f, 0.3f).mod (M::Env2, pos (A), 0.22f)
        .lfo (1, LfoShape::sine(), Bars2, LfoMode::Trigger).lfoPhase (1, 0.25f)
        .mod (M::Lfo2, level (C), 0.12f).mod (M::Lfo2, cut (0), oct (0.4f))
        .env (0, 0.008f, 0.8f, 0.85f, 0.45f)
        .mono (0.0f, false)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .reverb (0.08f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6500.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.12f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, level (C), 0.15f)
        .mod (M::ModWheel, pos (A), 0.22f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.08f)
        .macro (1, "SEVENTH").mod (M::Macro2, level (C), 0.22f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "r&b", "microtonal", "warm", "clean", "dry", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Undertone Pad", "Dark, hollow pad built downward from the note: one key sounds the fourth, fifth and sixth undertones of a tone two octaves above it (the note, a 5:4 third below and a 3:2 fifth below) over a soft sine an octave down, the minor chord the harmonic series makes when it is turned upside down. Play one key at a time and hold it, for dark hip-hop intros and still, low beds; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 depth, M3 time, M4 space; hard notes and aftertouch open it, and the mod wheel lowers the deepest tone from the sixth undertone to the seventh.")
        .wave (A, "Odd Bloom", 0.14f, 0.6f)                                                  // 1/4: the note
        .wave (B, "Odd Bloom", 0.1f, 0.46f).tune (B, 0, -4, 13.69f).pan (B, -0.25f)         // 1/5: 386 cents below
        .wave (C, "Triangle", 0.0f, 0.42f).tune (C, 0, -7, -1.96f).pan (C, 0.25f)           // 1/6: 702 cents below
        .sub (SubShape::Sine, -1, 0.32f)                                                     // 1/8
        .filter (0, FT::LP24, 1100.0f, 0.15f, 0.0f, 0.5f)
        .env (2, 1.2f, 0.5f, 1.0f, 0.5f).mod (M::Env3, level (C), 0.14f)                    // the deepest tone swells in
        .lfo (1, LfoShape::sine(), Bar1, LfoMode::Trigger).lfoPhase (1, 0.25f).mod (M::Lfo2, cut (0), oct (0.35f))
        .env (0, 0.01f, 0.8f, 0.9f, 0.45f)
        .mono (0.0f, false)
        .tape (0.03f, 0.02f, 0.5f, 0.0f, 0.3f)
        .reverb (0.08f, 1.5f, 0.55f, 0.65f).reverbTone (220.0f, 5000.0f, 35.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .mod (M::ModWheel, pitch (C), st (-2.6687f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.12f)
        .macro (1, "DEPTH").mod (M::Macro2, level (C), 0.2f).mod (M::Macro2, pid::SubLevel, 0.15f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "hip-hop", "microtonal", "dark", "hollow", "deep", "dry", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Crystal Air Pad", "Bright, breathy digital pad with a sparkle on top that speaks at once and stays close, for new-age beds and airy R&B: a glassy tone of sparse, bell-like partials with a shimmering spectral sparkle an octave above it, over a warm sine an octave down, with a breath of noise in every note. Hold chords; it speaks at once, holds, and stops half a second after you let go, with only a short room around it. M1 tone, M2 sparkle, M3 time, M4 space; hard notes sparkle more, aftertouch brings the breath up, and the mod wheel adds vibrato.")
        .wave (A, "Glass", 0.2f, 0.55f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .wave (C, "Shimmer", 0.35f, 0.3f).tune (C, 1)                                          // the sparkle, an octave up
        .noise (NoiseType::Pink, 0.1f, -0.3f)
        .filter (0, FT::LP12, 3600.0f, 0.12f, 0.0f, 0.35f)
        .lfo (1, LfoShape::triangle(), Bars2, LfoMode::Trigger).mod (M::Lfo2, pos (A), 0.3f).mod (M::Lfo2, pos (C), 0.15f)
        .env (1, 0.0f, 0.25f, 0.0f, 0.2f).mod (M::Env2, pid::NoiseLevel, 0.1f)
        .env (0, 0.01f, 0.6f, 0.85f, 0.45f)
        .voices (8)
        .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.2f)
        .chorus (0.15f, 0.25f, 0.25f)
        .reverb (0.1f, 1.0f, 0.35f, 0.4f).reverbTone (300.0f, 8000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (C), 0.15f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, pid::NoiseLevel, 0.08f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SPARKLE").mod (M::Macro2, pos (C), 0.2f).mod (M::Macro2, level (C), 0.12f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "ambient", "r&b", "airy", "glassy", "bright", "digital", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Comma Drift", "Warm, open pad whose upper voice drifts up by a comma and back over thirty seconds: a soft stack of octaves above the note rises 22 cents away from the saw and sine under it and settles pure again, so a slow, wide shimmer blooms and clears while you hold. Hold chords or single keys through long passages; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 drift, M3 time, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Analog Saw", 0.0f, 0.5f)
        .wave (B, "Sine Octaves", 0.3f, 0.34f).tune (B, 1).pan (B, 0.2f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .env (3, 15.0f, 15.0f, 0.0f, 1.0f).envShape (3, 0.0f, 0.0f, 0.0f)
        .mod (M::Env4, fine (B), ct (21.5f))                                                 // a syntonic comma, 81:80
        .filter (0, FT::LadderLP24, 1800.0f, 0.18f, 0.0f, 0.5f)
        .env (1, 0.0f, 1.0f, 0.3f, 0.4f).mod (M::Env2, cut (0), oct (0.8f))
        .lfo (1, LfoShape::sine(), Bars2, LfoMode::Trigger).lfoPhase (1, 0.25f).mod (M::Lfo2, cut (0), oct (0.35f))
        .env (0, 0.01f, 0.8f, 0.85f, 0.45f)
        .voices (8)
        .tape (0.04f, 0.02f, 0.5f, 0.0f, 0.3f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.08f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DRIFT").mod (M::Macro2, level (B), 0.12f).mod (M::Macro2, level (A), -0.1f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "downtempo", "evolving", "warm", "detuned", "analog", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Tritave Pad", "Hollow, glowing pad in the Bohlen-Pierce tuning, where thirteen steps of the keyboard fill a twelfth (3:1) instead of an octave: odd harmonics only, blooming up and down once every two bars, with a soft triangle under the note and a quiet twelfth above it. Play it as you would any pad and let the unfamiliar intervals ring: four steps up is a 7:5, six steps a 5:3, thirteen a twelfth. M1 tone, M2 bloom, M3 time, M4 space; hard notes and aftertouch bloom brighter, and the mod wheel adds vibrato.")
        .tuning ("Bohlen-Pierce (13 steps of 3/1)")
        .wave (A, "Odd Bloom", 0.15f, 0.55f)
        .wave (B, "Triangle", 0.0f, 0.55f)
        .wave (C, "Odd Bloom", 0.3f, 0.2f).tune (C, 1, 7, 1.96f).pan (C, 0.25f)             // 3:1, the period itself
        .filter (0, FT::LP12, 3000.0f, 0.12f, 0.0f, 0.4f)
        .lfo (1, LfoShape::triangle(), Bars2, LfoMode::Trigger).mod (M::Lfo2, pos (A), 0.18f).mod (M::Lfo2, cut (0), oct (0.3f))
        .env (0, 0.01f, 0.8f, 0.85f, 0.45f)
        .voices (8)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .chorus (0.12f, 0.2f, 0.25f)
        .reverb (0.08f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.12f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, pos (A), 0.12f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BLOOM").mod (M::Macro2, pos (A), 0.25f).mod (M::Macro2, level (C), 0.12f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "experimental", "ambient", "microtonal", "hollow", "evolving", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Seven Tone Pad", "Warm, round pad in seven equal steps to the octave, laid on the white keys: every step is the same 171 cents, so every third is a neutral one and any chord of white keys sounds neither major nor minor. Play chords on the white keys (the black ones are silent) and hold them; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 width, M3 time, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .tuningScl (kSevenEqual, "Seven equal steps", kWhiteKeys, "White keys, middle C first")
        .wave (A, "Analog Saw", 0.0f, 0.45f).unison (A, 2, 0.08f, 0.6f, 0.6f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Sine Octaves", 0.4f, 0.32f).tune (C, 1)
        .filter (0, FT::LadderLP24, 2000.0f, 0.2f, 0.0f, 0.5f)
        .env (1, 0.0f, 1.0f, 0.3f, 0.4f).mod (M::Env2, cut (0), oct (0.8f))
        .lfo (1, LfoShape::triangle(), Bar1, LfoMode::Trigger).mod (M::Lfo2, pos (C), 0.2f)
        .env (0, 0.01f, 0.8f, 0.85f, 0.45f)
        .voices (8)
        .tape (0.04f, 0.02f, 0.5f, 0.0f, 0.3f)
        .chorus (0.12f, 0.25f, 0.3f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.08f, 1.4f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WIDTH").mod (M::Macro2, detuneOf (A), 0.15f).mod (M::Macro2, pid::ChorusMix, 0.3f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "experimental", "ambient", "microtonal", "warm", "analog", "dry", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Textures: speak within 150 ms, hold, stop within 2.5 s
    // =========================================================================================
    b.add ("Texture", "Septimal Drone", "A beatless drone on one key: the root, a pure 3:2 fifth and a 7:4 harmonic seventh 969 cents up, over a sine an octave down, its brightness and the seventh's weight drifting slowly so the long note never stands still. Hold one key as long as the track needs (a new key moves the whole drone); it rises within a tenth of a second, holds, and dies two seconds after you let go. M1 tone, M2 seventh, M3 time, M4 space; hard notes are brighter, aftertouch brings the seventh forward, and the mod wheel opens the top.")
        .wave (A, "Tri to Saw", 0.3f, 0.55f)
        .wave (B, "Tri to Saw", 0.2f, 0.42f).tune (B, 0, 7, 1.96f).pan (B, -0.3f)            // 3:2
        .wave (C, "Triangle", 0.0f, 0.38f).tune (C, 0, 10, -31.17f).pan (C, 0.3f)            // 7:4
        .sub (SubShape::Sine, -1, 0.4f)
        .filter (0, FT::LP12, 1800.0f, 0.15f, 0.0f, 0.4f)
        .lfoHz (1, LfoShape::sine(), 0.09f, LfoMode::Trigger).lfoRandom (1, true).mod (M::Lfo2, cut (0), oct (0.6f))
        .lfoHz (2, LfoShape::sine(), 0.13f, LfoMode::Trigger).lfoPhase (2, 0.25f).mod (M::Lfo3, level (C), 0.12f)
        .env (0, 0.05f, 1.0f, 0.9f, 1.0f)
        .mono (0.0f, false)
        .tape (0.04f, 0.02f, 0.5f, 0.0f, 0.3f)
        .reverb (0.08f, 1.6f, 0.55f, 0.6f).reverbTone (250.0f, 6000.0f, 35.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, level (C), 0.15f)
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.2f)
        .macro (1, "SEVENTH").mod (M::Macro2, level (C), 0.2f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "experimental", "microtonal", "evolving", "warm", "deep", "dry", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Texture", "Beating Sines", "Two sines a hair apart an octave above the note, over a soft body at the note, each sent through its own filter, one panned left and one right, so the slow beating between them swings across the stereo field. The mod wheel sets how fast they beat, from about one beat a second at middle C to about eight, and the higher you play, the faster they beat. M1 tone, M2 beat, M3 time, M4 space; hard notes are brighter, and aftertouch brings the beating sines forward.")
        .wave (A, "Sine", 0.0f, 0.55f).tune (A, 1)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, 1, 0, 6.0f).toFilter2 (B)
        .wave (C, "Triangle", 0.0f, 0.5f).direct (C)
        .parallel()
        .filter (0, FT::LP12, 1400.0f, 0.2f, 0.0f, 0.8f).f (0, FltP::Pan, -0.7f)
        .filter (1, FT::LP12, 1400.0f, 0.2f, 0.0f, 0.8f).f (1, FltP::Pan, 0.7f)
        .lfoHz (1, LfoShape::sine(), 0.11f, LfoMode::Trigger).mod (M::Lfo2, cut (0), oct (0.5f)).mod (M::Lfo2, cut (1), oct (-0.5f))
        .env (0, 0.04f, 1.0f, 0.9f, 0.9f)
        .voices (8)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.2f)
        .reverb (0.06f, 1.2f, 0.45f, 0.6f).reverbTone (300.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.4f))
        .mod (M::ModWheel, fine (B), ct (47.0f))
        .mod (M::Aftertouch, level (A), 0.12f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, cut (1), oct (1.2f))
        .macro (1, "BEAT").mod (M::Macro2, pitch (B), st (0.24f))
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "experimental", "evolving", "wide", "clean", "parallel-filter", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Texture", "Harmonic Wind", "Wind that sounds a pure chord: noise blown through a comb tuned to the key, which picks out its harmonic series, and then through the Resonator tuned to the root, fifth, octave and twelfth, over a faint sine an octave down, in slow gusts. Hold one key or a chord (the Resonator follows the newest key) and let the gusts carry it; it rises within a tenth of a second and blows out two seconds after you let go. M1 tone, M2 resonance, M3 time, M4 space; hard notes and aftertouch blow harder, and the mod wheel lifts the gusts.")
        .noise (NoiseType::Pink, 0.75f, 0.0f)
        .wave (A, "Sine", 0.0f, 0.3f).tune (A, -1).direct (A)
        .filter (0, FT::CombPlus, 261.63f, 0.78f, 0.0f, 1.0f)
        .lfoHz (1, LfoShape::sine(), 0.18f, LfoMode::Trigger).lfoRandom (1, true)
        .mod (M::Lfo2, pid::NoiseLevel, 0.09f).mod (M::Lfo2, reso (0), 0.08f)
        .resonator (ResoChord::Fifth, 1.3f, 0.45f, 0.55f)
        .env (0, 0.05f, 1.0f, 0.9f, 0.6f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.4f, 0.0f, 0.25f)
        .eq (0.0f, 0.0f, -2.0f, 1000.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.08f, 1.4f, 0.5f, 0.55f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 300.0f)
        .mod (M::Velocity, pid::NoiseLevel, 0.1f)
        .mod (M::Aftertouch, pid::NoiseLevel, 0.1f)
        .mod (M::ModWheel, pid::NoiseColor, 0.3f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, pid::ResoBright, 0.3f).mod (M::Macro1, pid::NoiseColor, 0.2f)
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.1f).mod (M::Macro2, pid::ResoMix, 0.15f).mod (M::Macro2, pid::NoiseLevel, 0.05f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "experimental", "airy", "noisy", "evolving", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Bells: strike within 10 ms, stop within 2.5 s
    // =========================================================================================
    b.add ("Bells", "Partial Bell", "A glowing bell made of partials eight to sixteen of the tone an octave below the key: a pure partial an octave and a fifth up is spread by FM into its neighbours, the outer ones fading first and the centre last, while the key's own partial and a soft hum an octave down ring on after them, each in its own time. Single notes and open fifths in the middle and top of the keyboard suit it best; it strikes at once and rings about two seconds. M1 tone, M2 spread, M3 length, M4 space; hard notes spread wider, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.6f).tune (A, 1, 7, 1.96f).phase (A, 0.0f, 0.0f)          // partial 12 of the tone an octave down
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -1).phase (B, 0.0f, 0.0f)                   // partial 1: the modulator, silent
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.04f)
        .env (2, 0.0f, 0.8f, 0.0f, 0.4f).mod (M::Env3, xmodOf (A), 0.3f)                   // the outer partials fade first
        .wave (C, "Sine", 0.0f, 0.0f)                                                        // the key's own partial
        .env (3, 0.0f, 2.4f, 0.0f, 0.8f).mod (M::Env4, level (C), 0.55f)
        .sub (SubShape::Sine, -1, 0.25f)
        .env (1, 0.0f, 1.3f, 0.0f, 0.6f).mod (M::Env2, level (A), 0.2f)
        .env (0, 0.001f, 2.6f, 0.0f, 0.8f)
        .voices (10)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .reverb (0.08f, 1.5f, 0.5f, 0.5f).reverbTone (300.0f, 8000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.08f)
        .macro (1, "SPREAD").mod (M::Macro2, envP (2, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (3, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "experimental", "glassy", "metallic", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Courtyard Tone", "A soft, glassy FM tone for environmental and calm ambient music, made of sparse notes and long rests: a sine lit by a partial three and a half times its pitch (7:2) that fades back to the pure tone, over a warm sine an octave down, heard in a short, bright room. Play single notes or open intervals with space between them; each strikes gently, rings about two seconds and stops. M1 tone, M2 glass, M3 length, M4 space; hard notes are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.62f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 10, -31.17f).phase (B, 0.0f, 0.0f)       // 7:2
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.02f)
        .env (1, 0.0f, 0.6f, 0.05f, 0.4f).mod (M::Env2, xmodOf (A), 0.14f)
        .wave (C, "Triangle", 0.0f, 0.34f).tune (C, -1)
        .env (0, 0.004f, 2.0f, 0.0f, 0.9f)
        .voices (10)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .reverb (0.12f, 0.9f, 0.3f, 0.35f).reverbTone (250.0f, 9000.0f, 22.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.1f)
        .wheelVibrato (8.0f, 4.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.08f)
        .macro (1, "GLASS").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f).mod (M::Macro2, envP (1, EnvP::Sustain), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (0, EnvP::Decay), 0.08f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbDecay, 0.15f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "ambient", "glassy", "soft", "clean", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Spectral Chime", "A bright chime on a scattered set of partials that thin out in order, the highest first, as the spectrum glides from one scattered pattern to the next, so every strike differs a little, over a sine at the key that rings on. Play single notes and sparse chords in the middle and top of the keyboard; it strikes at once and rings about two seconds. M1 tone, M2 scatter, M3 length, M4 space; hard notes are brighter and more scattered, and the mod wheel adds vibrato.")
        .wave (A, "Partial Scatter", 0.15f, 0.55f)
        .env (1, 0.0f, 1.4f, 0.0f, 0.5f).mod (M::Env2, pos (A), 0.35f)
        .mod (M::Random, pos (A), 0.12f)
        .wave (B, "Sine", 0.0f, 0.5f)
        .wave (C, "Sine", 0.0f, 0.24f).tune (C, -1)
        .filter (0, FT::LP12, 2200.0f, 0.1f, 0.0f, 0.5f)
        .env (2, 0.0f, 0.9f, 0.0f, 0.4f).mod (M::Env3, cut (0), oct (2.2f))                // the top partials fade first
        .env (0, 0.001f, 2.4f, 0.0f, 0.8f)
        .voices (10)
        .tape (0.02f, 0.02f, 0.3f, 0.0f, 0.2f)
        .reverb (0.08f, 1.4f, 0.5f, 0.5f).reverbTone (300.0f, 8000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Velocity, pos (A), 0.1f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "SCATTER").mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.12f).mod (M::Macro3, envP (2, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "experimental", "glassy", "bright", "digital", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Leads: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Lead", "Harmonized Breath", "A breathy, rounded lead harmonised in pure intervals: a copy a just fifth above from the Pitch effect and a quiet voice a just fourth below, both at a low mix, for the processed wind-lead role in R&B and jazz-rap lines without imitating any instrument. Play one line at a time, overlapping notes to slide; it speaks at once and stops a fifth of a second after you let go. M1 tone, M2 harmony, M3 length, M4 space; hard notes are brighter, aftertouch adds breath, and the mod wheel adds vibrato.")
        .wave (A, "Triangle", 0.0f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.42f).tune (B, -1).direct (B)
        .wave (C, "Triangle", 0.0f, 0.24f).tune (C, 0, -5, 1.96f)                             // a just fourth below (4:3 down)
        .noise (NoiseType::Pink, 0.1f, 0.3f)
        .filter (0, FT::LP12, 2400.0f, 0.15f, 0.0f, 0.5f)
        .filter (1, FT::Formant, 800.0f, 0.3f, 0.0f, 0.0f).morph (1, 0.6f).f (1, FltP::Mix, 0.45f)
        .env (1, 0.0f, 0.6f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.6f)).mod (M::Env2, pid::NoiseLevel, 0.15f).mod (M::Env2, morphOf (1), 0.35f)
        .env (0, 0.006f, 1.0f, 0.85f, 0.2f)
        .mono (0.03f)
        .pitchFx (7, 0.22f, 0.0f, 0.7f, 50.0f, 1.96f)                                       // a just fifth above (3:2)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .delay (EighthD, 0.2f, 0.08f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 1.2f, 0.45f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, pid::NoiseLevel, 0.1f)
        .wheelVibrato (18.0f, 5.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, morphOf (1), 0.15f)
        .macro (1, "HARMONY").mod (M::Macro2, pid::PitchMix, 0.3f).mod (M::Macro2, level (C), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::DelayMix, 0.1f)
        .tags ({ "r&b", "hip-hop", "soft", "smooth", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Lead", "Harmonic Leap", "A lead that leaps up through its own harmonics: the mod wheel moves a pure partial from the note itself up to its ninth harmonic, and a second voice through its octaves, over a sine an octave down that holds the root, like one voice singing its overtones. Each note starts a harmonic or two up and drops into place; play slow lines and ride the wheel through the harmonics on held notes. M1 tone, M2 leap, M3 length, M4 space; hard notes start higher, aftertouch adds vibrato, and the wheel climbs the harmonics.")
        .wave (A, "Overtones", 0.0f, 0.55f)
        .wave (B, "Sine Octaves", 0.0f, 0.36f)
        .wave (C, "Sine", 0.0f, 0.36f).tune (C, -1)
        .env (1, 0.0f, 0.22f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.065f)
        .mod (M::ModWheel, pos (A), 0.258f)
        .mod (M::ModWheel, pos (B), 0.35f)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.005f, 1.0f, 0.85f, 0.2f)
        .mono (0.04f)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .delay (Eighth, 0.18f, 0.08f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 1.2f, 0.45f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.05f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .autoVibrato (12.0f, 5.0f, 0.35f, 0.4f)
        .lfoHz (3, LfoShape::sine(), 5.4f, LfoMode::Trigger)
        .mod (M::Lfo4, fine (A), ct (16.0f), M::Aftertouch).mod (M::Lfo4, fine (B), ct (16.0f), M::Aftertouch).mod (M::Lfo4, fine (C), ct (16.0f), M::Aftertouch)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, level (B), 0.12f)
        .macro (1, "LEAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::DelayMix, 0.1f)
        .tags ({ "ambient", "experimental", "smooth", "clean", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Lead", "Nineteen Lead", "A warm, singing lead in nineteen equal steps to the octave: each key is 63 cents from the next, about a third of a tone, so the thirds are purer than usual and lines slip between the familiar notes. Play lines one note at a time, overlapping to slide, for hip-hop and R&B melodies that bend between the keys; it speaks at once and stops a quarter of a second after you let go. M1 tone, M2 edge, M3 length, M4 space; hard notes are brighter, aftertouch and the mod wheel add vibrato, and with MPE each note bends on its own and sliding up a key opens it.")
        .tuning ("19 equal steps")
        .set (pid::MpeOn, 1.0f)
        .mod (M::Slide, cut (0), oct (0.8f))
        .wave (A, "Analog Saw", 0.0f, 0.65f)
        .wave (B, "Pulse Width", 0.3f, 0.4f).tune (B, -1)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .filter (0, FT::LadderLP24, 1500.0f, 0.22f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.7f, 0.25f, 0.2f).mod (M::Env2, cut (0), oct (1.8f))
        .env (0, 0.004f, 1.0f, 0.85f, 0.25f)
        .mono (0.05f)
        .tape (0.04f, 0.02f, 0.55f, 0.0f, 0.3f)
        .delay (EighthD, 0.22f, 0.08f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 1.2f, 0.45f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .wheelVibrato (14.0f, 5.4f)
        .lfoHz (2, LfoShape::sine(), 5.4f, LfoMode::Trigger)
        .mod (M::Lfo3, fine (A), ct (16.0f), M::Aftertouch).mod (M::Lfo3, fine (B), ct (16.0f), M::Aftertouch).mod (M::Lfo3, fine (C), ct (16.0f), M::Aftertouch)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "EDGE").mod (M::Macro2, reso (0), 0.2f).mod (M::Macro2, pos (B), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::DelayMix, 0.1f)
        .tags ({ "hip-hop", "r&b", "experimental", "microtonal", "warm", "analog", "mono", "mpe", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Chords: speak within 20 ms, stop within 1.5 s. One key is the chord (Mono).
    // =========================================================================================
    b.add ("Chords", "Just Major Chords", "One key plays a pure major triad, 4:5:6 (a 5:4 third 14 cents lower than the keyboard's and a 3:2 fifth), so the chord locks into one clear, glassy tone with no beating: round FM voices that bloom at the strike and settle, over a sine an octave below the root. Play one key at a time, a line of roots becoming a line of pure chords, for R&B, hip-hop and calm electronic music; it speaks at once and stops a third of a second after you let go. M1 tone, M2 bloom, M3 length, M4 space; hard notes and aftertouch bloom brighter, and the mod wheel adds vibrato.")
        .wave (A, "FM 1-1", 0.1f, 0.55f)
        .wave (B, "FM 1-1", 0.1f, 0.46f).tune (B, 0, 4, -13.69f).pan (B, -0.25f)            // 5:4
        .wave (C, "FM 1-1", 0.1f, 0.46f).tune (C, 0, 7, 1.96f).pan (C, 0.25f)               // 3:2
        .sub (SubShape::Sine, -1, 0.52f)
        .env (1, 0.0f, 0.8f, 0.05f, 0.3f).mod (M::Env2, pos (A), 0.24f).mod (M::Env2, pos (B), 0.24f).mod (M::Env2, pos (C), 0.24f)
        .mod (M::Env2, cut (0), oct (0.8f))
        .filter (0, FT::LP12, 2600.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.002f, 1.6f, 0.6f, 0.34f)
        .mono (0.0f, false)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .eq (0.0f, 1.5f, 0.0f, 280.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.1f).mod (M::Velocity, pos (B), 0.1f).mod (M::Velocity, pos (C), 0.1f)
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BLOOM").mod (M::Macro2, envP (1, EnvP::Sustain), 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "microtonal", "glassy", "clean", "dry", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "Just Minor Chords", "One key plays a pure minor triad, 10:12:15 (a 6:5 third 16 cents higher than the keyboard's and a 3:2 fifth): warm, rounded saws that lock together without beating, shaped by a closed vowel that opens a little on every chord, over a sine an octave below the root. Play one key at a time for dark, still progressions in R&B and hip-hop; it speaks at once and stops a third of a second after you let go. M1 tone, M2 closes the vowel, M3 length, M4 space; hard notes and aftertouch open the vowel, and the mod wheel adds vibrato.")
        .wave (A, "Analog Saw", 0.0f, 0.44f)
        .wave (B, "Analog Saw", 0.0f, 0.38f).tune (B, 0, 3, 15.64f).pan (B, -0.25f)         // 6:5
        .wave (C, "Analog Saw", 0.0f, 0.38f).tune (C, 0, 7, 1.96f).pan (C, 0.25f)           // 3:2
        .sub (SubShape::Sine, -1, 0.45f)
        .filter (0, FT::LP24, 1900.0f, 0.1f, 0.0f, 0.5f)
        .filter (1, FT::Formant, 700.0f, 0.3f, 0.0f, 0.0f).morph (1, 0.78f)
        .env (1, 0.0f, 0.7f, 0.25f, 0.3f).mod (M::Env2, morphOf (1), -0.2f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.003f, 1.5f, 0.6f, 0.34f)
        .mono (0.0f, false)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 240.0f)
        .mod (M::Velocity, morphOf (1), -0.15f)
        .mod (M::Aftertouch, morphOf (1), -0.15f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "VOWEL").mod (M::Macro2, morphOf (1), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "microtonal", "warm", "smooth", "dry", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "Neutral Third Chords", "One key plays the root, an 11:9 neutral third (347 cents, halfway between minor and major) and a pure 3:2 fifth: a chord that is neither bright nor sad, in hollow FM voices that bloom at the strike and sway in dotted eighths, over a sine an octave below the root. Play one key at a time and let the ambiguity carry the progression; it speaks at once and stops a third of a second after you let go. M1 tone, M2 sway, M3 length, M4 space; hard notes bloom brighter, aftertouch opens it, and the mod wheel adds vibrato.")
        .wave (A, "FM 2-1", 0.18f, 0.5f)
        .wave (B, "FM 2-1", 0.18f, 0.42f).tune (B, 0, 3, 47.41f).pan (B, -0.25f)           // 11:9
        .wave (C, "FM 2-1", 0.18f, 0.42f).tune (C, 0, 7, 1.96f).pan (C, 0.25f)             // 3:2
        .sub (SubShape::Sine, -1, 0.52f)
        .env (1, 0.0f, 0.6f, 0.15f, 0.3f).mod (M::Env2, pos (A), 0.16f).mod (M::Env2, pos (B), 0.16f).mod (M::Env2, pos (C), 0.16f)
        .filter (0, FT::LP12, 2800.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.002f, 1.6f, 0.6f, 0.34f)
        .mono (0.0f, false)
        .tremolo (EighthD, 0.3f, 0.3f, 0.3f)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .eq (0.0f, 1.5f, 0.0f, 280.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.1f).mod (M::Velocity, pos (B), 0.1f).mod (M::Velocity, pos (C), 0.1f)
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SWAY").mod (M::Macro2, pid::TremDepth, 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "experimental", "microtonal", "hollow", "rhythmic", "dry", "mono", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Plucks: strike within 10 ms, stop within 1.2 s
    // =========================================================================================
    b.add ("Pluck", "Uneven Pluck", "A bright, metallic pluck in the overtone scale, laid on the white keys: from middle C up they play harmonics 8 to 14 of a low C (9:8, 5:4, 11:8, 3:2, 13:8, 7:4), so the steps shrink as they rise and the fourth and sixth fall between the keys. Play lines and small chords on the white keys (the black ones are silent); each note strikes with a ringing FM edge and dies within a second. M1 tone, M2 metal, M3 length, M4 space; hard notes ring brighter.")
        .tuningScl (kOvertoneSeven, "Overtone scale (harmonics 8 to 14)", kWhiteKeys, "White keys, middle C first")
        .wave (A, "Sine", 0.0f, 0.62f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2, 10, -31.17f).phase (B, 0.0f, 0.0f)        // 7:1
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.02f)
        .env (1, 0.0f, 0.35f, 0.0f, 0.2f).mod (M::Env2, xmodOf (A), 0.18f)
        .wave (C, "Triangle", 0.0f, 0.4f).tune (C, -1)
        .filter (0, FT::LP12, 2800.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.001f, 0.7f, 0.0f, 0.3f)
        .voices (10)
        .tape (0.02f, 0.02f, 0.4f, 0.0f, 0.2f)
        .reverb (0.08f, 1.2f, 0.45f, 0.5f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.04f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, xmodOf (A), 0.05f)
        .macro (1, "METAL").mod (M::Macro2, envP (1, EnvP::Decay), 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "experimental", "ambient", "microtonal", "metallic", "bright", "plucky", "fm", "wavetable", "velocity" });

    b.add ("Pluck", "Five Step Pluck", "A warm, struck pluck in five near-equal steps to the octave, built from septimal ratios (8:7, 21:16, 3:2, 7:4) and laid on the keys C, D, E, G and A: every step is between a whole tone and a minor third, so any two neighbours make a soft, open interval. Play patterns on those keys (the others are silent), as you would on a pentatonic scale; each note strikes round and dies within a second. M1 tone, M2 strike, M3 length, M4 space; hard notes strike brighter.")
        .tuningScl (kFiveStep, "Five near-equal steps (septimal)", kFiveKeys, "C D E G A, middle C first")
        .wave (A, "Mallet Decay", 0.0f, 0.6f)
        .env (1, 0.0f, 0.5f, 0.0f, 0.2f).mod (M::Env2, pos (A), 0.55f)
        .wave (B, "Sine", 0.0f, 0.42f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.2f).tune (C, 1, 0, 3.0f)
        .filter (0, FT::LP12, 3600.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.001f, 0.8f, 0.0f, 0.3f)
        .voices (10)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .reverb (0.08f, 1.2f, 0.45f, 0.5f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Velocity, envP (1, EnvP::Decay), -0.04f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "STRIKE").mod (M::Macro2, envP (1, EnvP::Decay), -0.08f).mod (M::Macro2, level (C), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "experimental", "ambient", "microtonal", "warm", "plucky", "wavetable", "velocity" });

    b.add ("Pluck", "Pure Pluck", "One key plays a pure 3:2 fifth, a dyad with no beating, in a hollow, woody tone over a sine an octave below, for drone figures and repeated-note patterns in ambient, minimal and hip-hop loops. Play one key or a few at a time, repeating roots and octaves; each note strikes at once and dies within a second. M1 tone, M2 wood, M3 length, M4 space; hard notes are brighter and knock harder.")
        .wave (A, "Harmonic Comb", 0.3f, 0.55f)
        .wave (B, "Harmonic Comb", 0.3f, 0.46f).tune (B, 0, 7, 1.96f).pan (B, 0.2f)         // 3:2
        .wave (C, "Sine", 0.0f, 0.42f).tune (C, -1)
        .filter (0, FT::LP12, 1700.0f, 0.12f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.3f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.2f))
        .env (0, 0.001f, 0.9f, 0.0f, 0.3f)
        .voices (10)
        .transient (0.0f, 0.0f)
        .tape (0.03f, 0.02f, 0.45f, 0.0f, 0.25f)
        .reverb (0.08f, 1.2f, 0.45f, 0.5f).reverbTone (300.0f, 7000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Velocity, pid::TransAttack, 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "WOOD").mod (M::Macro2, pos (A), 0.25f).mod (M::Macro2, pos (B), 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "hip-hop", "hollow", "plucky", "clean", "wavetable", "velocity" });

    // =========================================================================================
    // Sequences: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Sequence", "Drifting Pulse", "Two pulses on one held note: one locked to the tempo in sixteenths, the other running free half a percent faster a pure twelfth above, so they start together, slide into a flam, then into an even double time, and back in line about every twenty-five seconds at 120 BPM. Hold a note or a chord and let the two pulses phase against each other; it speaks at once and stops half a second after you let go. M1 tone, M2 decay, M3 echo, M4 space; hard notes are brighter, and the mod wheel brings the free pulse forward.")
        .wave (A, "Pulse Width", 0.3f, 0.0f)
        .wave (B, "Pulse Width", 0.3f, 0.0f).tune (B, 1, 7, 1.96f).pan (B, 0.3f)             // 3:1
        .wave (C, "Triangle", 0.0f, 0.0f).tune (C, -1)
        .lfo (1, LfoShape::square(), Sixteenth, LfoMode::Trigger).lfoSmooth (1, 0.25f)
        .modUni (M::Lfo2, level (A), 0.72f).modUni (M::Lfo2, level (C), 0.62f)
        .lfoHz (2, LfoShape::square(), 8.04f, LfoMode::Trigger).lfoSmooth (2, 0.25f)        // 0.5 % faster than 1/16 at 120 BPM
        .modUni (M::Lfo3, level (B), 0.58f)
        .filter (0, FT::LP12, 2400.0f, 0.15f, 0.0f, 0.4f)
        .env (0, 0.003f, 1.0f, 1.0f, 0.3f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.45f, 0.0f, 0.2f)
        .delay (EighthD, 0.25f, 0.1f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 1.2f, 0.45f, 0.5f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, level (B), 0.15f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DECAY").mod (M::Macro2, pos (A), 0.2f).mod (M::Macro2, pos (B), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "experimental", "ambient", "rhythmic", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Sequence", "Microstep Pattern", "A held note that steps in sixteenths through the tiny steps of thirty-one equal divisions of the octave (39 cents, a little over a third of a semitone), in a short figure that circles the note and comes back, over a steady body at the note: a shimmer of pitches between the keys in a swung pulse. Hold one note or a chord; it speaks at once and stops half a second after you let go. M1 tone, M2 slide, M3 echo, M4 space; hard notes are brighter, and the mod wheel opens the filter.")
        .wave (A, "Analog Square", 0.0f, 0.55f)
        .wave (B, "Analog Saw", 0.0f, 0.3f).tune (B, 1)
        .wave (C, "Triangle", 0.0f, 0.44f).tune (C, -1)
        .seq (0, { 0.0f, 0.25f, 0.0f, -0.25f, 0.0f, 0.5f, 0.25f, 0.0f, 0.0f, -0.25f, -0.5f, -0.25f }, Sixteenth, SeqMode::Free)
        .modBi (M::Seq1, pitch (A), st (1.5484f)).modBi (M::Seq1, pitch (B), st (1.5484f))   // 0.25 = one step of 31 equal (38.71 cents)
        .seq (1, { 1.0f, 0.55f, 0.8f, 0.0f, 1.0f, 0.55f, 0.0f, 0.8f }, Sixteenth, SeqMode::Free).seqSwing (1, 0.12f)
        .amp (0.0f).modUni (M::Seq2, pid::AmpLevel, 1.0f)
        .filter (0, FT::LP24, 2600.0f, 0.25f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.003f, 1.0f, 1.0f, 0.3f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.5f, 0.0f, 0.25f)
        .delay (EighthD, 0.25f, 0.1f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 1.2f, 0.45f, 0.5f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (1.2f))
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SLIDE").mod (M::Macro2, seqParam (0, SeqP::Glide), 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .seqSlidesAll (0, 0.0f)
        .tags ({ "experimental", "hip-hop", "rhythmic", "warm", "sequencer", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Arps: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Arp", "Overtone Climb", "An arp that climbs the harmonic series of what you hold: every new sixteenth plays the next harmonic of its key, the root, the octave, the twelfth, the double octave and the pure major third above that (0, +1200, +1902, +2400 and +2786 cents), then starts again, over a soft root that pulses with it. Hold one key for a clean climb, or a chord for the harmonics to fall across its notes; it speaks at once and stops half a second after you let go. M1 tone, M2 length, M3 echo, M4 space; hard notes are brighter, and the mod wheel adds a soft FM shine.")
        .arp (ArpMode::Up, Sixteenth, 0.6f, 1)
        .seq (0, { 0.0f, 0.43069f, 0.68266f, 0.86131f, 1.0f }, Sixteenth, SeqMode::PerNote)
        .wave (A, "Triangle", 0.0f, 0.65f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .modBi (M::Seq1, pitch (A), st (27.863f)).modBi (M::Seq1, pitch (B), st (27.863f))
        .wave (C, "Sine", 0.0f, 0.24f).tune (C, 1)
        .modBi (M::Seq1, pitch (C), st (27.863f))
        .sub (SubShape::Triangle, -1, 0.5f)
        .filter (0, FT::LP12, 3600.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.002f, 0.25f, 0.3f, 0.2f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.45f, 0.0f, 0.2f)
        .delay (EighthD, 0.25f, 0.1f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 1.2f, 0.45f, 0.5f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, xmodOf (A), 0.12f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.12f).mod (M::Macro2, envP (0, EnvP::Sustain), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "ambient", "experimental", "plucky", "bright", "arp", "sequencer", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Spectral Arp", "A round sixteenth-note arp through the Spectral effect, whose shift steps in time between unison, a pure 5:4 third, a 3:2 fifth and a 7:4 seventh, so every note is doubled by a shifted copy of itself at a new pure interval. Hold a chord and let the pattern play; it speaks at once and stops half a second after you let go. M1 tone, M2 shift, M3 echo, M4 space; hard notes are brighter, and the mod wheel blurs the copy.")
        .arp (ArpMode::UpDown, Sixteenth, 0.5f, 2)
        .wave (A, "Tri to Saw", 0.25f, 0.68f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Square", 0.0f, 0.18f).tune (C, 1)
        .filter (0, FT::LP12, 2600.0f, 0.12f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.15f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.002f, 0.3f, 0.35f, 0.22f)
        .voices (8)
        .spectral (0.0f, 0.42f, 0.0f, 0.0f)
        .seq (0, { 0.0f, 0.32193f, 0.58496f, 0.80736f }, Sixteenth, SeqMode::Free)
        .modBi (M::Seq1, pid::SpecShift, 0.5f)                                               // 1 = 12 semitones
        .tape (0.02f, 0.02f, 0.45f, 0.0f, 0.2f)
        .delay (EighthD, 0.25f, 0.1f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 1.2f, 0.45f, 0.5f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, pid::SpecBlur, 0.4f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SHIFT").mod (M::Macro2, pid::SpecMix, 0.2f).mod (M::Macro2, pid::SpecTilt, 0.15f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "experimental", "ambient", "digital", "rhythmic", "arp", "sequencer", "wavetable", "velocity", "mod-wheel" });
}

} // namespace cnoidal::bank
