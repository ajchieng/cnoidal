// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Drone & Ornament", pack 15 of docs/presets-500-plan.md: the synth roles in desi
// hip-hop and Bollywood, Arabic pop and mahraganat, rai electro, Turkish arabesk and psych,
// Persian pop, Ethio-groove and North African chaabi electro. Every sound is named for what it
// sounds like and does, never for a culture or an instrument; the tradition goes in the notes.
//
// What the bank did not have, and this pack leans on: a buzzing drone (the Jawari Buzz table, a
// bridge's buzz made in code, and a comb rung by noise), sympathetic resonance (the Resonator,
// following the keys), quarter-tone inflection (the mod wheel lowers a note 50 cents, as the
// quarter-tone switch of a keyboard made for maqam does), ornaments (a grace-note scoop, a wide
// shake under aftertouch, MPE bends of an octave) and odd meters (7/8 and 9/8 from S1).
//
// Six sounds carry a tuning (docs/design-preset-tuning.md): Rast on C, a twelve-note scale whose
// E and B sit a quarter-tone flat, so the white keys play maqam Rast from C and, with B flat,
// Bayati from D. They are Quarter Wheel Lead, Ornament Lead, Auto Wail, Wooden Pluck, Modal Pad
// and Quarter Bass, and each still lowers any note a quarter-tone from the wheel.
//
// Held to the plan's rules for new sounds: solid at M3 and M4 zero (the drones hold while the key
// is down and stop within their limits after it), a body layer under every character layer, drift
// and tape, mono below 200 Hz, no reverb on the basses, macros in R8's order (M1 tone, M2
// character, M3 time, M4 space, or SUB and KNOCK on the basses), and no tune baked into the two
// sequences: they pulse one held note in 2+2+3 and 2+2+2+3.
//
// The brief, one line per sound (role, then behaviour):
//   Lead      Quarter Wheel Lead (the wheel lowers a quarter-tone, vibrato on aftertouch), Ornament
//             Lead (a semitone scoop into every note, delayed vibrato), Long Bend Lead (MPE, bends
//             of 12 semitones), Shaking Lead (aftertouch shakes the pitch up to 2 semitones),
//             Pinched Lead (narrow pulse through a formant 'e'), Wobble Tone Lead (the wide-vibrato
//             electric lead of Ethio-groove), Auto Wail (bright, hard-tuned, fast vibrato)
//   Texture   Buzzing Drone (root and fifth on Jawari Buzz, a comb rung by noise), Fifth Drone
//             (clean root and pure fifth, brightness drifting), Tidal Drone (rises and falls 4 dB,
//             like breath), Heat Shimmer (air whose high partials waver, through Spectral)
//   Pluck     Snapping Twang (bright, nasal, a pitch flick), Buzz Pluck (a buzzing comb edge),
//             Wooden Pluck (dark and woody, quarter-tone wheel), Hammered Halo (a struck tone that
//             rings sympathetic resonances)
//   Pad       Sympathetic Ring (the Resonator follows the keys), Fourth Pad (one key, a stack of
//             fourths, slow beating), Modal Pad (quarter-tone wheel on chords)
//   Bass      Drone Bass (a held fifth over the root), Quarter Bass (quarter-tone wheel, short slides)
//   Sequence  Seven Beat (7/8 as 2+2+3), Nine Beat (9/8 as 2+2+2+3)
//   Drums     Low Knock (on the Tom Low sample: the low open stroke), Bright Tak (on the Rim sample:
//             the high ringing stroke)
//   Vocal     Chant Drone (the Choir Ohh sample held, its vowel turning slowly)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // Rast on C: twelve notes, E and B a quarter-tone flat; the black keys stay where they are, so
    // B flat and E flat are at hand for Bayati, Kurd and Hijaz. A is 440 Hz.
    const char* const kRastScl =
        "! rast-on-c.scl\n"
        "Rast on C: E and B a quarter-tone flat, the other keys in twelve equal steps\n"
        " 12\n"
        "!\n"
        " 100.0\n 200.0\n 300.0\n 350.0\n 500.0\n 600.0\n 700.0\n 800.0\n 900.0\n 1000.0\n 1050.0\n 2/1\n";
    const char* const kRastName = "Rast on C (E and B a quarter-tone flat)";

    // The wheel lowers every oscillator that is on by a quarter-tone (50 cents), as the
    // quarter-tone switch of a keyboard made for maqam does: full wheel is a quarter-tone down.
    Sound& quarterToneWheel (Sound& s)
    {
        for (int osc = 0; osc < kNumOscs; ++osc)
            if (s.p.values[oscParam (osc, OscP::On)] >= 0.5f)
                s.mod (M::ModWheel, fine (osc), -ct (50.0f));
        return s;
    }
}

void addDroneOrnament (Bank& b)
{
    b.pack ("Drone & Ornament");

    // =========================================================================================
    // Lead: mono lines with inflection under the hands
    // =========================================================================================
    quarterToneWheel (b.add ("Lead", "Quarter Wheel Lead", "A warm, slightly nasal mono lead for maqam lines in Arabic pop and Arabic trap, tuned to Rast on C, so E and B sit a quarter-tone flat. The mod wheel lowers any note a further quarter-tone for the steps between the keys, aftertouch brings in a vibrato that widens as you press, and overlapping notes slide. M1 tone, M2 edge, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Tri to Saw", 0.45f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1)
        .wave (C, "Odd Even", 0.55f, 0.18f).tune (C, 1, 0, 4.0f)
        .filter (0, FT::LP24, 2400.0f, 0.2f, 0.15f, 0.5f)
        .env (2, 0.001f, 0.35f, 0.35f, 0.2f).mod (M::Env3, cut (0), oct (1.2f))
        .env (0, 0.004f, 0.8f, 0.85f, 0.18f)
        .mono (0.045f, true, true)
        .lfoHz (2, LfoShape::sine(), 5.6f).mod (M::Lfo3, fine (A), ct (32.0f), M::Aftertouch).mod (M::Lfo3, fine (B), ct (32.0f), M::Aftertouch)
        .mod (M::Lfo3, fine (C), ct (32.0f), M::Aftertouch)
        .mod (M::Velocity, cut (0), oct (0.9f))
        .dist (DistType::Tube, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .delay (EighthD, 0.25f, 0.0f).delayTone (250.0f, 5000.0f)
        .reverb (0.08f, 1.0f, 0.45f, 0.5f).reverbTone (220.0f, 8000.0f, 30.0f)
        .drift (0)
        .tuningScl (kRastScl, kRastName))
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.4f))
        .macro (1, "EDGE").mod (M::Macro2, pos (A), 0.45f).mod (M::Macro2, pid::DistDrive, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.22f).mod (M::Macro4, pid::DelayMix, 0.18f)
        .tags ({ "pop", "hip-hop", "trap", "microtonal", "warm", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    quarterToneWheel (b.add ("Lead", "Ornament Lead", "A round, singing mono lead that scoops up into every note from a semitone below in about 20 ms, the grace note of maqam, raga and Persian pop lines, then grows a vibrato once the note holds. It is tuned to Rast on C (E and B a quarter-tone flat), and the mod wheel lowers any note a further quarter-tone. M1 tone, M2 scoop, M3 length, M4 space; hard notes scoop deeper and brighter.")
        .wave (A, "Clipped Sine", 0.55f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.35f).tune (B, -1)
        .wave (C, "Dual Formant", 0.35f, 0.25f)
        .env (1, 0.0f, 0.022f, 0.0f, 0.02f).mod (M::Env2, pitch (A), -st (1.0f)).mod (M::Env2, pitch (B), -st (1.0f)).mod (M::Env2, pitch (C), -st (1.0f))
        .filter (0, FT::LP12, 3200.0f, 0.15f, 0.1f, 0.4f)
        .env (0, 0.003f, 0.9f, 0.85f, 0.2f)
        .mono (0.035f, true, true)
        .mod (M::Velocity, cut (0), oct (0.8f)).mod (M::Velocity, envP (1, EnvP::Decay), 0.01f)
        .dist (DistType::Tape, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 1.0f, 0.45f, 0.5f).reverbTone (220.0f, 8000.0f, 30.0f)
        .drift (0)
        .tuningScl (kRastScl, kRastName))
        .autoVibrato (22.0f, 5.3f, 0.35f, 0.45f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.4f))
        .macro (1, "SCOOP").mod (M::Macro2, envP (1, EnvP::Decay), 0.06f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "pop", "hip-hop", "microtonal", "smooth", "warm", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Long Bend Lead", "A smooth, hollow mono lead for long, slow slides in Persian and Arabic pop and R&B: on an MPE controller each note bends a whole octave either way, so a finger carries a line from note to note by hand. Overlap notes for a slow glide, slide up the key to open it, and use the mod wheel for a slow vibrato. M1 tone, M2 hollow, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Cnoidal", 0.35f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.2f).tune (C, 1, 7)
        .filter (0, FT::LP12, 2600.0f, 0.12f, 0.0f, 0.4f)
        .env (2, 0.002f, 0.6f, 0.4f, 0.2f).mod (M::Env3, cut (0), oct (0.8f))
        .env (0, 0.005f, 1.0f, 0.9f, 0.2f)
        .mono (0.12f, true, true)
        .bend (12).set (pid::MpeOn, 1.0f).set (pid::MpeBend, 12.0f)
        .mod (M::Slide, cut (0), oct (1.2f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .chorus (0.2f, 0.4f, 0.35f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 1.0f, 0.45f, 0.5f).reverbTone (220.0f, 8000.0f, 30.0f)
        .drift (0)
        .wheelVibrato (20.0f, 5.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.4f))
        .macro (1, "HOLLOW").mod (M::Macro2, pos (A), 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "pop", "r&b", "smooth", "hollow", "cnoidal", "wavetable", "velocity", "mod-wheel", "mpe", "glide", "mono" });

    b.add ("Lead", "Shaking Lead", "A firm, square-edged mono lead whose pitch shakes wide and fast as you press into a held note, up to two semitones either way, the heavy ornament of Persian and Turkish singing. Aftertouch sets the width of the shake, the mod wheel adds a narrower one of its own, and overlapping notes slide. M1 tone, M2 speed, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Analog Square", 0.4f, 0.75f)
        .wave (B, "Triangle", 0.0f, 0.45f).tune (B, -1)
        .filter (0, FT::LP24, 2200.0f, 0.18f, 0.1f, 0.5f)
        .env (2, 0.001f, 0.3f, 0.4f, 0.2f).mod (M::Env3, cut (0), oct (1.0f))
        .env (0, 0.004f, 0.9f, 0.85f, 0.18f)
        .mono (0.04f, true, true)
        .lfoHz (1, LfoShape::sine(), 6.4f)
        .mod (M::Lfo2, pitch (A), st (2.0f), M::Aftertouch).mod (M::Lfo2, pitch (B), st (2.0f), M::Aftertouch)
        .mod (M::Lfo2, fine (A), ct (40.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (40.0f), M::ModWheel)
        .mod (M::Velocity, cut (0), oct (0.9f))
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 1.0f, 0.45f, 0.5f).reverbTone (220.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.4f))
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (1), 0.6f * rateX2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "pop", "hip-hop", "punchy", "analog", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Lead", "Pinched Lead", "A nasal, pinched, shrill mono lead for the festive wedding-lead role in Bollywood and desi hip-hop hooks: a narrow pulse through a formant held on 'e', over a round body an octave down so it never turns thin. A quick vibrato grows as a note holds, and the mod wheel squeezes the formant toward 'i'. M1 tone, M2 pinch, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Pulse Width", 0.82f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1).toFilter2 (B)
        .wave (C, "Saw", 0.0f, 0.2f).tune (C, 0, 0, 7.0f)
        .parallel()
        .filter (0, FT::Formant, 1050.0f, 0.55f, 0.0f, 0.15f).morph (0, 0.25f)
        .filter (1, FT::LP12, 1800.0f, 0.1f)
        .env (0, 0.003f, 0.8f, 0.85f, 0.18f)
        .mono (0.03f, true, true)
        .mod (M::Velocity, cut (0), oct (0.35f)).mod (M::Velocity, level (C), 0.15f)
        .mod (M::ModWheel, morphOf (0), 0.2f)
        .dist (DistType::Tube, 0.3f, 0.5f)
        .fxFilter (FT::LP12, 6500.0f, 0.05f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.25f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 1.0f, 0.45f, 0.5f).reverbTone (220.0f, 8000.0f, 30.0f)
        .drift (1)
        .autoVibrato (18.0f, 6.2f, 0.25f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.25f)).mod (M::Macro1, pid::FxfCutoff, oct (1.0f))
        .macro (1, "PINCH").mod (M::Macro2, pos (A), 0.1f).mod (M::Macro2, reso (0), 0.25f).mod (M::Macro2, level (A), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "pop", "hip-hop", "bright", "aggressive", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Lead", "Wobble Tone Lead", "A hollow, buzzy electric lead with a wide, steady vibrato and a little drive, for the wandering pentatonic lines of Ethio-groove and the hip-hop that samples it. It plays one note at a time and slides between overlapping notes; the mod wheel widens the vibrato further and aftertouch opens the tone. M1 tone, M2 drive, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Square Build", 0.4f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1)
        .wave (C, "Square", 0.0f, 0.12f).tune (C, 1, 0, -5.0f)
        .filter (0, FT::LP12, 2600.0f, 0.2f, 0.2f, 0.5f)
        .env (2, 0.001f, 0.25f, 0.5f, 0.2f).mod (M::Env3, cut (0), oct (0.8f))
        .env (0, 0.003f, 0.7f, 0.8f, 0.18f)
        .mono (0.03f, true, true)
        .lfoHz (1, LfoShape::sine(), 6.0f)
        .mod (M::Lfo2, fine (A), ct (36.0f)).mod (M::Lfo2, fine (B), ct (36.0f)).mod (M::Lfo2, fine (C), ct (36.0f))
        .mod (M::Lfo2, pitch (A), st (0.5f), M::ModWheel).mod (M::Lfo2, pitch (B), st (0.5f), M::ModWheel)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .dist (DistType::Tube, 0.4f, 0.6f)
        .phaser (0.2f, 0.3f, 0.35f, 1600.0f, 0.2f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 1.0f, 0.45f, 0.5f).reverbTone (220.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.4f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.35f).mod (M::Macro2, pid::DistLevel, -2.0f / 36.0f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "hip-hop", "pop", "hollow", "vintage", "gritty", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    quarterToneWheel (b.add ("Lead", "Auto Wail", "A bright, hard-tuned, wailing mono lead for the street-wedding lines of mahraganat and Arabic pop: notes snap from one to the next with almost no slide, a fast vibrato comes in as they hold, and a vowel gives it a voice. It is tuned to Rast on C (E and B a quarter-tone flat), and the mod wheel lowers any note a further quarter-tone. M1 tone, M2 vowel, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Analog Saw", 0.3f, 0.75f).unison (A, 3, 0.1f, 0.6f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1)
        .filter (0, FT::LP24, 3800.0f, 0.15f, 0.1f, 0.4f)
        .env (0, 0.002f, 0.8f, 0.85f, 0.15f)
        .mono (0.018f, true, true)
        .env (1, 0.0f, 0.03f, 0.0f, 0.02f).mod (M::Env2, fine (A), ct (25.0f)).mod (M::Env2, fine (B), ct (25.0f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .vowel (0.6f, 0.55f, 0.0f, 0.5f, 0.0f, 0.0f, 0.55f)
        .dist (DistType::Tube, 0.35f, 0.5f)
        .fxFilter (FT::LP12, 7000.0f, 0.05f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .delay (Sixteenth, 0.2f, 0.0f).delayTone (300.0f, 5000.0f)
        .reverb (0.08f, 1.0f, 0.45f, 0.5f).reverbTone (220.0f, 8000.0f, 30.0f)
        .drift (1)
        .tuningScl (kRastScl, kRastName))
        .autoVibrato (26.0f, 7.4f, 0.18f, 0.15f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "VOWEL").mod (M::Macro2, pid::VowelVowel, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.22f).mod (M::Macro4, pid::DelayMix, 0.18f)
        .tags ({ "pop", "hip-hop", "microtonal", "bright", "aggressive", "unison", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Texture: drones that hold, full and steady, and stop within two seconds of the key
    // =========================================================================================
    b.add ("Texture", "Buzzing Drone", "A bright, buzzing root-and-fifth drone from one key, the buzz of a wide bridge that a vibrating wire grazes: the Jawari Buzz table blooms and fades slowly under the note while a comb rung by noise hums along at the root. Hold one key under a whole section of desi hip-hop or a raga-flavoured intro, or a root and its octave for more weight; it stops soon after you let go. M1 buzz, M2 bloom, M3 length, M4 space.")
        .wave (A, "Jawari Buzz", 0.55f, 0.7f)
        .wave (B, "Jawari Buzz", 0.35f, 0.45f).tune (B, 0, 7, 2.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .lfoHz (1, LfoShape::sine(), 0.12f).lfoPhase (1, 0.25f).mod (M::Lfo2, pos (A), 0.25f).mod (M::Lfo2, pos (B), 0.25f)
        .noise (NoiseType::Pink, 0.35f).set (pid::NoiseFilterBal, 1.0f)
        .parallel()
        .filter (0, FT::LP24, 2600.0f, 0.1f, 0.0f, 0.5f).mod (M::Lfo2, cut (0), oct (0.5f))
        .filter (1, FT::CombPlus, 261.63f, 0.93f, 0.0f, 1.0f).morph (1, 0.35f)
        .env (0, 0.03f, 1.0f, 1.0f, 0.5f)
        .dist (DistType::Tape, 0.25f, 0.5f)
        .fxFilter (FT::LP12, 7500.0f, 0.05f)
        .chorus (0.3f, 0.3f, 0.4f)
        .tape (0.08f, 0.05f, 0.3f, 0.0f, 0.25f)
        .stereo (1.3f, 200.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "BUZZ").mod (M::Macro1, pos (A), 0.3f).mod (M::Macro1, pos (B), 0.3f)
        .macro (1, "BLOOM").mod (M::Macro2, lfoRate (1), 3.0f * rateX2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f).mod (M::Macro3, envP (0, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.12f)
        .tags ({ "ambient", "hip-hop", "experimental", "bright", "evolving", "organic", "long", "wavetable" });

    b.add ("Texture", "Fifth Drone", "A clean, steady root-and-fifth drone from one key, the fifth tuned pure, two cents above the keyboard's, so the two lock without beating, its brightness drifting slowly up and down. Hold one key as a tonal floor under a hip-hop or ambient track, or two a fifth apart for a wider stack; it stops soon after you let go. M1 tone, M2 drift, M3 length, M4 space.")
        .wave (A, "Sine Octaves", 0.25f, 0.75f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, 0, 7, 2.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .filter (0, FT::LP12, 1400.0f, 0.1f, 0.0f, 0.5f)
        .lfoHz (1, LfoShape::sine(), 0.06f).lfoPhase (1, 0.25f).mod (M::Lfo2, cut (0), oct (0.8f)).mod (M::Lfo2, pos (A), 0.2f)
        .env (0, 0.02f, 1.0f, 1.0f, 0.45f)
        .tape (0.05f, 0.03f, 0.3f, 0.0f, 0.2f)
        .chorus (0.3f, 0.3f, 0.45f)
        .stereo (1.3f, 200.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DRIFT").mod (M::Macro2, lfoRate (1), 3.0f * rateX2).mod (M::Macro2, pos (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f).mod (M::Macro3, envP (0, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.12f)
        .tags ({ "ambient", "hip-hop", "clean", "warm", "smooth", "long", "wavetable" });

    b.add ("Texture", "Tidal Drone", "A warm, breathing drone that rises and falls by about 4 dB every six seconds, like slow breath, with a soft hiss of air swelling on each rise. Hold one key or an open fifth under a verse of R&B or ambient music; it stays full at its lowest and stops soon after you let go. M1 tone, M2 breath, M3 length, M4 space.")
        .wave (A, "Hum to Ah", 0.3f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.2f).tune (C, 0, 7)
        .noise (NoiseType::Pink, 0.12f, -0.3f)
        .filter (0, FT::LP12, 1600.0f, 0.1f, 0.0f, 0.5f)
        .lfoHz (1, LfoShape::sine(), 0.16f).lfoPhase (1, 0.25f)
        .mod (M::Lfo2, pos (A), 0.2f).mod (M::Lfo2, cut (0), oct (0.5f)).mod (M::Lfo2, pid::NoiseLevel, 0.08f)
        .env (0, 0.02f, 1.0f, 1.0f, 0.45f)
        .tremoloHz (0.16f, 0.37f)
        .chorus (0.3f, 0.3f, 0.4f)
        .tape (0.06f, 0.03f, 0.3f, 0.0f, 0.2f)
        .stereo (1.3f, 200.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BREATH").mod (M::Macro2, pid::NoiseLevel, 0.12f).mod (M::Macro2, pid::TremDepth, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f).mod (M::Macro3, envP (0, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.12f)
        .tags ({ "ambient", "r&b", "warm", "soft", "evolving", "organic", "long", "wavetable" });

    b.add ("Texture", "Heat Shimmer", "Warm air over a soft, full tone, its high partials wavering like heat over a road: the Air sample wanders through a narrow band whose centre drifts at random, smeared by the Spectral effect, over a root and fifth that keep it from turning thin. Hold one key or a chord for a shimmering bed under ambient and experimental tracks; it stops soon after you let go. M1 tone, M2 shimmer, M3 length, M4 space.")
        .sample (A, "Air", 0.7f).toFilter2 (A)
        .wave (B, "Sine", 0.0f, 0.7f)
        .wave (C, "Triangle", 0.0f, 0.3f).tune (C, 0, 7)
        .sub (SubShape::Sine, -1, 0.3f)
        .parallel()
        .filter (0, FT::LP12, 2400.0f, 0.1f, 0.0f, 0.4f)
        .filter (1, FT::BP24, 1200.0f, 0.5f)
        .lfoHz (1, LfoShape::sine(), 0.6f).lfoRandom (1, true).mod (M::Lfo2, cut (1), oct (0.7f))
        .lfoHz (2, LfoShape::sine(), 0.11f).mod (M::Lfo3, cut (0), oct (0.5f))
        .spectral (0.35f, 1.0f, -0.35f, 0.0f)
        .env (0, 0.01f, 1.0f, 1.0f, 0.45f)
        .fxFilter (FT::LP12, 4000.0f, 0.05f)
        .chorus (0.3f, 0.3f, 0.4f)
        .tape (0.05f, 0.03f, 0.3f, 0.0f, 0.3f)
        .stereo (1.3f, 200.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pid::FxfCutoff, oct (0.5f))
        .macro (1, "SHIMMER").mod (M::Macro2, pid::SpecBlur, 0.3f).mod (M::Macro2, level (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f).mod (M::Macro3, envP (0, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.12f)
        .tags ({ "ambient", "experimental", "airy", "warm", "evolving", "sample", "wavetable" });

    // =========================================================================================
    // Pluck: short, with a body under the snap
    // =========================================================================================
    b.add ("Pluck", "Snapping Twang", "A very bright, nasal, short pluck that snaps in with a quick pitch flick from above, for the one-note riffs that drive bhangra-style beats and desi hip-hop hooks. Play it in tight, repeated rhythms on one or two notes; hard notes flick wider and snap brighter. M1 tone, M2 flick, M3 length, M4 space.")
        .wave (A, "Pulse Width", 0.75f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.5f)
        .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1)
        .env (1, 0.0f, 0.018f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (2.0f)).mod (M::Env2, pitch (B), st (2.0f))
        .filter (0, FT::Formant, 1250.0f, 0.5f, 0.0f, 0.2f).morph (0, 0.4f)
        .filter (1, FT::LP12, 3200.0f, 0.1f, 0.0f, 0.3f)
        .env (2, 0.0f, 0.25f, 0.0f, 0.1f).mod (M::Env3, cut (1), oct (1.5f)).mod (M::Env3, morphOf (0), -0.25f)
        .env (0, 0.001f, 0.32f, 0.0f, 0.12f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.01f).mod (M::Velocity, cut (1), oct (0.8f))
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 0.9f, 0.4f, 0.5f).reverbTone (220.0f, 8000.0f, 25.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.2f))
        .macro (1, "FLICK").mod (M::Macro2, envP (1, EnvP::Decay), 0.04f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.04f).mod (M::Macro3, envP (0, EnvP::Release), 0.06f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "hip-hop", "pop", "bright", "plucky", "short", "wavetable", "velocity" });

    b.add ("Pluck", "Buzz Pluck", "A pluck with a buzzing edge, the Jawari Buzz table struck bright and settling as the note dies, through a comb tuned a fifth above each note that gives the attack its rasp. Play short lines and drone figures on it for desi hip-hop and experimental beats; hard notes buzz brighter. M1 tone, M2 buzz, M3 length, M4 space.")
        .wave (A, "Jawari Buzz", 0.55f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1)
        .env (2, 0.0f, 0.5f, 0.0f, 0.2f).mod (M::Env3, pos (A), -0.5f)
        .filter (0, FT::CombPlus, 392.0f, 0.55f, 0.0f, 1.0f).morph (0, 0.4f)
        .f (0, FltP::Mix, 0.6f)
        .filter (1, FT::LP12, 2000.0f, 0.1f, 0.0f, 0.3f)
        .env (3, 0.0f, 0.2f, 0.0f, 0.1f).mod (M::Env4, cut (1), oct (0.8f))
        .env (0, 0.001f, 0.75f, 0.0f, 0.15f)
        .mod (M::Velocity, cut (1), oct (0.8f)).mod (M::Velocity, pos (A), 0.1f)
        .dist (DistType::Tape, 0.4f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 0.9f, 0.4f, 0.5f).reverbTone (220.0f, 8000.0f, 25.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.2f))
        .macro (1, "BUZZ").mod (M::Macro2, reso (0), 0.3f).mod (M::Macro2, pos (A), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "hip-hop", "experimental", "bright", "plucky", "gritty", "wavetable", "velocity" });

    quarterToneWheel (b.add ("Pluck", "Wooden Pluck", "A dark, woody, short pluck with a soft click at the front, for maqam lines in Arabic and Turkish pop and the trap that borrows them. It is tuned to Rast on C (E and B a quarter-tone flat), and the mod wheel lowers any note a further quarter-tone. M1 tone, M2 wood, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Pluck Decay", 0.25f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1)
        .env (2, 0.0f, 0.35f, 0.0f, 0.2f).mod (M::Env3, pos (A), 0.55f)
        .noise (NoiseType::Brown, 0.25f)
        .env (3, 0.0f, 0.012f, 0.0f, 0.01f).mod (M::Env4, pid::NoiseLevel, 0.3f)
        .filter (0, FT::LP24, 1500.0f, 0.15f, 0.1f, 0.5f)
        .env (1, 0.0f, 0.15f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (1.3f))
        .env (0, 0.001f, 0.38f, 0.0f, 0.14f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .dist (DistType::Tube, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.35f, 0.0f, 0.3f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 0.9f, 0.4f, 0.5f).reverbTone (220.0f, 8000.0f, 25.0f)
        .drift (1)
        .tuningScl (kRastScl, kRastName))
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.3f))
        .macro (1, "WOOD").mod (M::Macro2, pos (A), 0.3f).mod (M::Macro2, pid::NoiseLevel, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.06f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "pop", "trap", "hip-hop", "microtonal", "dark", "organic", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Hammered Halo", "A bright, hammered tone that rings a small halo of resonances tuned to each note, its root, fifth and octave, which die away within a second of the key, for the glittering runs of Persian and Indian pop. Play quick repeated notes and broken chords on it; hard notes strike harder and ring brighter. M1 tone, M2 halo, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.15f)
        .env (2, 0.0f, 0.16f, 0.0f, 0.1f).mod (M::Env3, xmodOf (A), 0.35f)
        .wave (C, "Triangle", 0.0f, 0.4f).tune (C, -1)
        .filter (0, FT::LP12, 6000.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.0005f, 0.42f, 0.0f, 0.15f)
        .mod (M::Velocity, envP (2, EnvP::Decay), 0.05f).mod (M::Velocity, pid::ResoBright, 0.2f)
        .resonator (ResoChord::Fifth, 0.7f, 0.6f, 0.35f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 0.9f, 0.4f, 0.5f).reverbTone (220.0f, 8000.0f, 25.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f)).mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "HALO").mod (M::Macro2, pid::ResoMix, 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.06f).mod (M::Macro3, pid::ResoDecay, 0.04f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.1f)
        .tags ({ "pop", "hip-hop", "bright", "glassy", "metallic", "fm", "wavetable", "velocity" });

    // =========================================================================================
    // Pad: quick to speak, quick to stop
    // =========================================================================================
    b.add ("Pad", "Sympathetic Ring", "A warm, full pad whose chords ring a bank of tuned resonances on the newest key's root, fourth and fifth, which sing along and die away within a second of the release, for R&B and desi hip-hop. Play held chords and let each new top note retune the ring; aftertouch and the mod wheel make it ring brighter. M1 tone, M2 ring, M3 length, M4 space; hard notes ring louder.")
        .wave (A, "Spectral Tilt", 0.35f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.2f).tune (C, 1, 0, 5.0f)
        .filter (0, FT::LP12, 2000.0f, 0.1f, 0.0f, 0.4f)
        .env (2, 0.005f, 0.8f, 0.5f, 0.3f).mod (M::Env3, cut (0), oct (0.8f))
        .lfoHz (1, LfoShape::sine(), 0.25f).lfoPhase (1, 0.25f).mod (M::Lfo2, cut (0), oct (0.4f)).mod (M::Lfo2, pos (A), 0.2f)
        .env (0, 0.008f, 1.0f, 0.85f, 0.3f)
        .resonator (ResoChord::Sus, 0.85f, 0.55f, 0.4f)
        .mod (M::Velocity, pid::ResoMix, 0.15f).mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::ModWheel, pid::ResoBright, 0.3f).mod (M::Aftertouch, pid::ResoBright, 0.3f)
        .chorus (0.35f, 0.35f, 0.45f)
        .tape (0.05f, 0.03f, 0.3f, 0.0f, 0.2f)
        .stereo (1.4f, 200.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.4f))
        .macro (1, "RING").mod (M::Macro2, pid::ResoMix, 0.25f).mod (M::Macro2, pid::ResoBright, 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f).mod (M::Macro3, pid::ResoDecay, 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.12f)
        .tags ({ "r&b", "hip-hop", "warm", "lush", "metallic", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Fourth Pad", "A modal, open pad that stacks two fourths on every key, root, fourth and flat seventh, so one finger plays a quartal chord for R&B and hip-hop, its upper notes beating slowly and its tone breathing once a bar. Play single notes for open modal harmony or two for dense clusters; the mod wheel and aftertouch open it. M1 tone, M2 beat, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Sine Octaves", 0.4f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, 0, 5, 3.0f)
        .wave (C, "Triangle", 0.0f, 0.4f).tune (C, 0, 10, -4.0f)
        .sub (SubShape::Sine, -1, 0.35f)
        .filter (0, FT::LP12, 1900.0f, 0.12f, 0.0f, 0.4f)
        .lfo (1, LfoShape::sine(), Bar1, LfoMode::Trigger).lfoPhase (1, 0.25f).mod (M::Lfo2, cut (0), oct (0.4f)).mod (M::Lfo2, pos (A), 0.15f)
        .env (0, 0.01f, 1.0f, 0.9f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::ModWheel, cut (0), oct (1.0f)).mod (M::Aftertouch, cut (0), oct (0.8f))
        .chorus (0.35f, 0.3f, 0.45f)
        .tape (0.05f, 0.03f, 0.3f, 0.0f, 0.2f)
        .stereo (1.4f, 200.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.4f))
        .macro (1, "BEAT").mod (M::Macro2, fine (B), ct (6.0f)).mod (M::Macro2, fine (C), -ct (6.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f).mod (M::Macro3, envP (0, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.12f)
        .tags ({ "r&b", "hip-hop", "ambient", "warm", "hollow", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    quarterToneWheel (b.add ("Pad", "Modal Pad", "A warm, vocal-toned pad for modal chords in Arabic and Turkish pop and hip-hop, tuned to Rast on C, so E and B sit a quarter-tone flat and a chord on C has a neutral third between major and minor. The mod wheel lowers every note a further quarter-tone, and the tone turns slowly once a bar. M1 tone, M2 grain, M3 length, M4 space; hard notes are brighter.")
        .wave (A, "Dual Formant", 0.3f, 0.6f).unison (A, 2, 0.12f, 0.7f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .wave (C, "Triangle", 0.0f, 0.35f)
        .filter (0, FT::LP24, 1800.0f, 0.15f, 0.1f, 0.4f)
        .lfo (1, LfoShape::sine(), Bar1, LfoMode::Trigger).lfoPhase (1, 0.25f).mod (M::Lfo2, cut (0), oct (0.35f)).mod (M::Lfo2, pos (A), 0.2f)
        .env (0, 0.01f, 1.0f, 0.9f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .dist (DistType::Tape, 0.2f, 0.4f)
        .chorus (0.3f, 0.35f, 0.4f)
        .tape (0.05f, 0.03f, 0.35f, 0.0f, 0.25f)
        .stereo (1.3f, 200.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .drift (0)
        .tuningScl (kRastScl, kRastName))
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.4f))
        .macro (1, "GRAIN").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pid::TapeSat, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f).mod (M::Macro3, envP (0, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.12f)
        .tags ({ "pop", "hip-hop", "microtonal", "warm", "analog", "unison", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Bass: a firm attack, a clean mono floor, no reverb
    // =========================================================================================
    b.add ("Bass", "Drone Bass", "A deep bass that plays its own fifth above the root from one key, the open drone of Bollywood and desi hip-hop low ends: a clean sine floor with a buzzing fifth held over it, on the Jawari Buzz table. Play long roots and let the fifth carry the harmony, overlap notes for a short slide, and open it with the mod wheel. M1 tone, M2 fifth, M3 length, M4 sub; hard notes are brighter.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Jawari Buzz", 0.35f, 0.45f).tune (B, 0, 7).phase (B, 0.0f, 0.0f)
        .wave (C, "Triangle", 0.0f, 0.2f).tune (C, 1).phase (C, 0.0f, 0.0f)
        .filter (0, FT::LP24, 1600.0f, 0.15f, 0.2f, 0.3f)
        .env (2, 0.001f, 0.4f, 0.3f, 0.2f).mod (M::Env3, cut (0), oct (1.4f))
        .env (1, 0.0005f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (4.0f))
        .env (0, 0.001f, 1.5f, 0.7f, 0.2f)
        .mono (0.07f, true, true)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 180.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "FIFTH").mod (M::Macro2, level (B), 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.12f)
        .tags ({ "hip-hop", "pop", "deep", "warm", "sub", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    quarterToneWheel (b.add ("Bass", "Quarter Bass", "A round, heavy sub for Arabic trap and maqam-led hip-hop, with a short knock at the front and a short slide between overlapping notes. It is tuned to Rast on C (E and B a quarter-tone flat), and the mod wheel lowers any note a further quarter-tone. M1 tone, M2 drive, M3 length, M4 knock; hard notes drive harder.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Tube Bass", 0.55f, 0.5f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.025f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (7.0f)).mod (M::Env2, pitch (B), st (7.0f))
        .filter (0, FT::LP24, 2400.0f, 0.1f, 0.0f, 0.4f)
        .env (2, 0.001f, 0.5f, 0.2f, 0.2f).mod (M::Env3, level (B), 0.2f)
        .env (0, 0.001f, 2.0f, 0.6f, 0.2f)
        .mono (0.085f, true, true)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .dist (DistType::SoftClip, 0.45f, 0.55f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 180.0f)
        .drift (0)
        .tuningScl (kRastScl, kRastName))
        .macro (0, "TONE").mod (M::Macro1, level (B), 0.3f).mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, pid::DistLevel, 1.0f / 36.0f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.06f)
        .tags ({ "trap", "hip-hop", "microtonal", "sub", "deep", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    // =========================================================================================
    // Sequence: one held note, pulsing in an odd meter
    // =========================================================================================
    b.add ("Sequence", "Seven Beat", "One held note pulsing in 7/8, counted 2+2+3, a woody knock over a round body: S1 accents the first of each group, so a held root walks in the limping seven of Turkish and Balkan dance music, brought into hip-hop. Hold a root or an open fifth under a beat in the same meter, or against a straight four for a cross-rhythm; hard notes are brighter. M1 tone, M2 accent, M3 length, M4 space.")
        .wave (A, "FM 3-1", 0.35f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .seq (0, { 1.0f, 0.3f, 1.0f, 0.3f, 1.0f, 0.3f, 0.3f }, Eighth, SeqMode::Trigger)
        .lfo (0, LfoShape::pulseDecay(), Eighth, LfoMode::Trigger)
        .amp (0.35f).modUni (M::Lfo1, pid::AmpLevel, 0.65f, M::Seq1)
        .filter (0, FT::LP24, 900.0f, 0.2f, 0.1f, 0.4f)
        .modUni (M::Lfo1, cut (0), oct (1.5f), M::Seq1)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.2f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .delay (Eighth, 0.2f, 0.0f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 0.9f, 0.4f, 0.5f).reverbTone (220.0f, 8000.0f, 25.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "ACCENT").mod (M::Macro2, pid::AmpLevel, -0.07f).mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, lfoParam (0, LfoP::Smooth), 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "hip-hop", "experimental", "rhythmic", "percussive", "organic", "sequencer", "wavetable", "velocity" });

    b.add ("Sequence", "Nine Beat", "One held note pulsing in 9/8, counted 2+2+2+3, over a clean sine floor: S1 accents the first of each group, and each accent opens the Jawari Buzz table into a brighter buzz, for Turkish-flavoured hip-hop and experimental beats. Hold a root or a fifth under a 9/8 groove, or let it run against a straight beat; hard notes are brighter. M1 tone, M2 buzz, M3 length, M4 space.")
        .wave (A, "Jawari Buzz", 0.3f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1)
        .seq (0, { 1.0f, 0.3f, 1.0f, 0.3f, 1.0f, 0.3f, 1.0f, 0.3f, 0.3f }, Eighth, SeqMode::Trigger)
        .modUni (M::Seq1, pos (A), 0.4f)
        .lfo (0, LfoShape::pulseDecay(), Eighth, LfoMode::Trigger)
        .amp (0.35f).modUni (M::Lfo1, pid::AmpLevel, 0.65f, M::Seq1)
        .filter (0, FT::LP24, 1400.0f, 0.15f, 0.1f, 0.4f)
        .modUni (M::Lfo1, cut (0), oct (1.2f), M::Seq1)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.2f)
        .dist (DistType::Tape, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .delay (Eighth, 0.2f, 0.0f).delayTone (300.0f, 5000.0f)
        .reverb (0.06f, 0.9f, 0.4f, 0.5f).reverbTone (220.0f, 8000.0f, 25.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "BUZZ").mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, lfoParam (0, LfoP::Smooth), 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::DelayMix, 0.15f)
        .tags ({ "hip-hop", "experimental", "rhythmic", "bright", "sequencer", "wavetable", "velocity" });

    // =========================================================================================
    // Drums: the low and high strokes of a hand drum, on the drum samples
    // =========================================================================================
    b.add ("Drums", "Low Knock", "A short, round, low knock on the Tom Low sample, tuned down and thickened with a sine thump, for the deep open stroke in the drum patterns of Arabic, Turkish and desi pop and hip-hop. It follows the key you play, so a run of notes tunes the stroke, and the mod wheel lengthens it; hard hits are fuller and brighter. M1 tone, M2 thump, M3 length, M4 room.")
        .sample (A, "Tom Low", 1.0f).tune (A, 0, -4)
        .wave (B, "Sine", 0.0f, 0.55f).tune (B, -1, 0).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (B), st (7.0f)).mod (M::Env2, pitch (A), st (1.5f))
        .env (2, 0.0f, 0.18f, 0.0f, 0.12f).mod (M::Env3, level (B), 0.35f)
        .filter (0, FT::LP12, 2200.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (1.0f)).mod (M::Velocity, level (B), 0.15f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .env (0, 0.0005f, 0.32f, 0.0f, 0.12f).e (0, EnvP::Hold, 0.03f).envShape (0, 0.0f, 0.4f, -0.45f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::HardClip, 0.2f, 1.0f)
        .transient (-0.2f, 0.3f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .reverb (0.0f, 0.6f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "THUMP").mod (M::Macro2, level (B), 0.2f).mod (M::Macro2, envP (1, EnvP::Decay), 0.03f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "hip-hop", "pop", "percussive", "deep", "short", "dry", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Bright Tak", "A short, bright high stroke on the Rim sample, tuned up, with a short ring at a fixed pitch on its tail, for the sharp edge strokes in the drum patterns of Arabic, Turkish and desi pop and hip-hop. Every key plays the same stroke, and the mod wheel lengthens the ring; hard hits ring brighter. M1 tone, M2 ring, M3 length, M4 room.")
        .sample (A, "Rim", 1.0f).fixedPitch (A).tune (A, 0, 3)
        .filter (0, FT::HP12, 250.0f, 0.05f)
        .env (0, 0.0005f, 0.22f, 0.0f, 0.1f).e (0, EnvP::Hold, 0.03f).envShape (0, 0.0f, 0.4f, -0.45f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::HardClip, 0.8f, 1.0f)
        .transient (-0.5f, 0.8f)
        .resonator (ResoChord::Unison, 0.35f, 0.7f, 0.35f).set (pid::ResoFollow, (float) ResoFollow::Fixed).set (pid::ResoNote, 76.0f)
        .mod (M::Velocity, pid::ResoBright, 0.2f)
        .mod (M::ModWheel, pid::ResoDecay, 0.1f)
        .reverb (0.0f, 0.6f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, pid::ResoBright, 0.25f).mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "RING").mod (M::Macro2, pid::ResoMix, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "hip-hop", "pop", "percussive", "bright", "short", "dry", "sample", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Vocal: a held voice
    // =========================================================================================
    b.add ("Vocal", "Chant Drone", "A low, held choir drone on the Choir Ohh sample over a sine an octave down, its vowel turning slowly as it holds, for the sung drones under devotional music and desi hip-hop intros. Hold one note or an open fifth; aftertouch and the mod wheel brighten the vowel. M1 tone, M2 vowel, M3 length, M4 space; hard notes are brighter.")
        .sample (A, "Choir Ohh", 0.8f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, -1)
        .filter (0, FT::LP12, 3200.0f, 0.1f, 0.0f, 0.3f)
        .vowel (2.5f, 0.5f, 0.0f, 0.09f, 0.2f, 0.0f, 0.45f)
        .env (0, 0.004f, 1.0f, 1.0f, 0.35f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::ModWheel, pid::VowelVowel, -0.15f).mod (M::Aftertouch, pid::VowelVowel, -0.15f)
        .tape (0.05f, 0.03f, 0.3f, 0.0f, 0.2f)
        .stereo (1.0f, 200.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "VOWEL").mod (M::Macro2, pid::VowelDepth, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f).mod (M::Macro3, envP (0, EnvP::Attack), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.12f)
        .tags ({ "ambient", "hip-hop", "warm", "dark", "organic", "long", "sample", "wavetable", "velocity", "mod-wheel", "aftertouch" });
}

} // namespace cnoidal::bank
