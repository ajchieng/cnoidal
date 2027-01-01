// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Soft Focus": the soft side of R&B, pluggnb and lo-fi hip-hop, from the research
// report's "Three packs and five templates" (reports/Synth factory preset banks.md). It comes
// after Weight, and like it every sound is held to the solid, polished and novelty checks of
// docs/presets-500-plan.md as well as the style guide.
//
// Soft is not slow here. Chords speak within 20 ms and stop within a second and a half, pads and
// voices within 60 ms, bells within 10 ms: the softness comes from the tone, from velocity (a
// gentle start and a darker top when played lightly) and from aftertouch, not from a fade-in or a
// long tail. Each sound has a body layer under its character layer, the slow drift and the Tape
// effect of the polish recipe, a dip in the boxy band where it helps, a mono low end, and little
// or no reverb (M4 brings the space). Macros follow R8: M1 tone, M2 character, M3 time, M4 space.
// No sound is named or built as keys, an electric piano or any other instrument: the chords that
// sit in that role are FM and warm poly chords that voice ninths and slash chords cleanly.
//
// The brief, one line per sound (role, then behaviour):
//   Chords  Sway Chords (a triangle and soft octaves swaying in dotted eighths, locked to the
//           tempo); in the electric-piano role, without imitating one: Porcelain Chords
//           (bell-like FM, a 6:1 partial that strikes and fades and leaves a sine), Pearl Chords
//           (mellow FM at 1:1 over a triangle an octave below, velocity to the index), Ribbon
//           Chords (warm poly: two soft saws and a triangle through a closed formant that opens
//           a little on each chord)
//   Pad     pure and dry, wear on M2: Clear Bed (sines at the root and a twelfth over a triangle
//           octave, an FM breath at the front, the twelfth and the filter breathing once a bar),
//           Paper Bed (a sine and its octaves through a resonant filter that steps in quarter
//           notes), Hum Bed (a closed hum over a sine, the mouth opening under aftertouch)
//           lusher, for pluggnb, with chorus and a dotted-eighth echo at 10 % (M4 brings the rest):
//           Candle Pad (two pulses over a sine an octave below), Halo Pad (a sine lit by FM three
//           octaves up), Velour Pad (a square over a sine an octave below, through a slow phaser)
//   Bells   glassy: Pale Bell (FM at an uneven ratio over a sine, a quiet glass partial two
//           octaves up), Frost Chime (a ring that is strong at the strike and fades to the sine,
//           with a short pitch drop), Drop Chime (a sine bell that drops into the note from an
//           octave up); dark: Velvet Bell (a sine struck by a modulator an octave below it: a
//           soft thud of partials, not a glint)
//   Lead    Silk Line (a sine glide lead, 20 ms between overlapping notes, a soft FM edge that
//           settles pure), Breathy Line (a triangle and a sine with the Breath sample at the
//           front, a short glide, late vibrato, MPE slide to breath), Drift Porta (a soft lead
//           that glides into every note, about 90 ms), Round Line (a hollow square over a sine
//           with a soft peak in the middle, vibrato under aftertouch)
//   Vocal   vowel pads on the voice samples: Low Oohs (the Ooh voices over a sine, rounded by the
//           Vowel effect), Breath Ahs (the Aah voices with breath, a vowel that steps in half
//           notes)
//
// Dropped after the owner listened (2027-01-02), with no notes: Low Lamp Chords (a phase-
// distorted tone over a sine, worn tape), Knock Comp (a comb with a knock and a click), Pocket
// Comp (a soft-synced sine), Hush Chords (a triangle-to-saw through the Vowel effect) and Dim
// Chime (a dark FM triangle); Ember Chords (a leaning pulse through a ladder) and Glow Bed
// (stacked sine octaves) as thin or plastic. That is 7 of 27, over the plan's 20 % stop rule,
// and it takes out the quick comping chords and most of the warm poly ones.
//
// Distinct from the shipped bank (`novelty "Soft Focus"`): the Hip-Hop & R&B pack's pure pads
// and comping chords are sines, triangles and pulses through a low-pass, so each sound here
// differs in what it is made of, not only in how it moves: FM at 1:1, 6:1 or 8:1, a ring, a
// formant or vowel, a hum, a sine and its octaves, a layer an octave below or a twelfth above.
// Every one keeps at least 4.3 dB from every older sound by its spectrum alone. None uses the
// Rotary, the Resonator, granular SCAN, FREEZE or Hyper, whose sound changes on main after the
// sixth audit.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addSoftFocus (Bank& b)
{
    b.pack ("Soft Focus");

    // =========================================================================================
    // Chords: speak within 20 ms, stop within 1.5 s
    // =========================================================================================
    b.add ("Chords", "Sway Chords", "Soft, warm chords that sway in dotted eighths, locked to the tempo, for R&B and slow hip-hop: a triangle and soft octaves whose level leans back and forth under the chord. Hold chords through a bar and let the sway carry them; they stop a third of a second after you let go. M1 tone, M2 sway, M3 length, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Triangle", 0.0f, 0.35f)
        .wave (B, "Sine Octaves", 0.2f, 0.4f)
        .filter (0, FT::LP12, 2400.0f, 0.1f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.5f, 0.2f, 0.2f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.002f, 1.5f, 0.6f, 0.3f)
        .voices (8)
        .tremolo (EighthD, 0.4f, 0.3f, 0.3f)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.2f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (B), 0.2f)
        .macro (1, "SWAY").mod (M::Macro2, pid::TremDepth, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "soft", "rhythmic", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "Porcelain Chords", "Clear, bell-like FM chords for R&B and pluggnb: a sine struck by a partial two octaves and a fifth up that fades and leaves the pure tone ringing under it. Voice ninths and slash chords high or low; they stay clean and stop a third of a second after you let go. M1 tone, M2 shine, M3 length, M4 space; hard notes strike brighter, aftertouch brings the shine back, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.02f)
        .env (1, 0.0f, 0.5f, 0.1f, 0.3f).mod (M::Env2, xmodOf (A), 0.18f)
        .wave (C, "Triangle", 0.0f, 0.2f).tune (C, -1)
        .env (0, 0.001f, 2.0f, 0.4f, 0.32f)
        .voices (8)
        .tape (0.02f, 0.02f, 0.25f, 0.0f, 0.2f)
        .chorus (0.18f, 0.3f, 0.3f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .mod (M::Aftertouch, xmodOf (A), 0.08f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "SHINE").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "glassy", "clean", "dry", "fm", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "Pearl Chords", "Round, mellow FM chords for slow R&B: a sine modulated at one to one, so hard notes bloom into a warm buzz and soft ones stay round, over a soft triangle an octave below. Play full voicings in the middle of the keyboard; they stop a third of a second after you let go. M1 tone, M2 bloom, M3 length, M4 space; aftertouch brings the bloom back, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.7f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.06f)
        .env (1, 0.0f, 0.8f, 0.25f, 0.3f).mod (M::Env2, xmodOf (A), 0.15f)
        .wave (C, "Triangle", 0.0f, 0.3f).tune (C, -1)
        .env (0, 0.002f, 1.6f, 0.55f, 0.32f)
        .voices (8)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.25f)
        .chorus (0.15f, 0.3f, 0.3f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::Aftertouch, xmodOf (A), 0.08f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "BLOOM").mod (M::Macro2, envP (1, EnvP::Sustain), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "warm", "smooth", "dry", "fm", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Chords", "Ribbon Chords", "Smooth, warm poly chords with a closed vowel in their body, for R&B: two soft saws a few cents apart over a triangle, shaped by a formant filter that opens a little on every chord. Play full, slow voicings; they stop a third of a second after you let go. M1 tone, M2 vowel, M3 length, M4 space; hard notes and aftertouch open the vowel, and the mod wheel adds vibrato.")
        .wave (A, "Analog Saw", 0.0f, 0.4f).unison (A, 2, 0.06f, 0.6f, 0.5f)
        .wave (B, "Triangle", 0.0f, 0.55f)
        .filter (0, FT::LP24, 1100.0f, 0.1f, 0.0f, 0.5f)
        .filter (1, FT::Formant, 700.0f, 0.3f, 0.0f, 0.0f).morph (1, 0.8f)
        .env (1, 0.0f, 0.7f, 0.25f, 0.3f).mod (M::Env2, morphOf (1), -0.2f).mod (M::Env2, cut (0), oct (0.8f))
        .env (0, 0.003f, 1.5f, 0.6f, 0.32f)
        .voices (8)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.25f)
        .chorus (0.15f, 0.3f, 0.3f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, morphOf (1), -0.15f)
        .mod (M::Aftertouch, morphOf (1), -0.15f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "VOWEL").mod (M::Macro2, morphOf (1), -0.15f).mod (M::Macro2, filterParam (1, FltP::Level), -0.09f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "smooth", "warm", "dry", "unison", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Pads: speak within 60 ms, hold while the key is down, stop within 1.5 s
    // =========================================================================================
    b.add ("Pad", "Clear Bed", "A pure, dry pad for R&B ballads: sines at the root and a fifth above the octave over a soft triangle octave, with a faint FM breath at the front of each chord. Hold chords; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 wear, M3 time, M4 space; hard notes breathe brighter, aftertouch brings the fifth forward, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.6f)
        .wave (B, "Triangle", 0.0f, 0.45f).tune (B, 1)
        .wave (C, "Sine", 0.0f, 0.2f).tune (C, 1, 7)
        .xmod (A, XmodMode::FM, XmodSrc::OscC, 0.0f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.12f)
        .filter (0, FT::LP12, 2600.0f, 0.05f, 0.0f, 0.4f)
        .lfo (1, LfoShape::sine(), Bar1, LfoMode::Trigger).mod (M::Lfo2, level (C), 0.15f).mod (M::Lfo2, cut (0), oct (0.4f))
        .env (0, 0.01f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .tape (0.04f, 0.02f, 0.55f, 0.0f, 0.25f)
        .reverb (0.0f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.05f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, level (C), 0.15f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, xmodOf (A), 0.06f)
        .macro (1, "WEAR").mod (M::Macro2, pid::TapeWow, 0.3f).mod (M::Macro2, pid::TapeAge, 0.4f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "r&b", "hip-hop", "clean", "soft", "dry", "fm", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Paper Bed", "A pure, dry pad for R&B and hip-hop, a sine and its octaves through a soft resonant filter that steps open and shut in quarter notes, locked to the tempo, so held chords keep time with the beat. Hold chords; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 wear, M3 time, M4 space; hard notes and aftertouch step wider, and the mod wheel adds vibrato.")
        .wave (A, "Even Bloom", 0.12f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.45f)
        .filter (0, FT::LP12, 900.0f, 0.35f, 0.0f, 0.4f)
        .seq (0, { 0.6f, 0.0f, 0.3f, 0.0f }, Quarter).mod (M::Seq1, cut (0), oct (2.0f))
        .env (0, 0.01f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .tape (0.04f, 0.02f, 0.3f, 0.0f, 0.25f)
        .reverb (0.0f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "WEAR").mod (M::Macro2, pid::TapeWow, 0.3f).mod (M::Macro2, pid::TapeAge, 0.4f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "r&b", "hip-hop", "soft", "rhythmic", "dry", "sequencer", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Hum Bed", "A pure, dry hum for R&B and hip-hop: a closed, mouth-shut tone over a plain sine, the mouth opening a little under aftertouch. Hold chords under a vocal; it speaks at once, holds, and stops half a second after you let go. M1 tone, M2 wear, M3 time, M4 space; hard notes start a little more open, and the mod wheel adds vibrato.")
        .wave (A, "Hum to Ah", 0.05f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.55f)
        .filter (0, FT::LP12, 2400.0f, 0.05f, 0.0f, 0.4f)
        .env (0, 0.01f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .lfo (1, LfoShape::sine(), Bars2, LfoMode::Trigger).mod (M::Lfo2, pos (A), 0.06f)
        .tape (0.04f, 0.02f, 0.3f, 0.0f, 0.25f)
        .reverb (0.0f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pos (A), 0.1f)
        .mod (M::Aftertouch, pos (A), 0.25f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WEAR").mod (M::Macro2, pid::TapeWow, 0.3f).mod (M::Macro2, pid::TapeAge, 0.4f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "r&b", "hip-hop", "soft", "warm", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Candle Pad", "A warm, lush pad for pluggnb and R&B: two soft pulses over a sine an octave below, in a slow chorus, with a quiet dotted-eighth echo behind it. Hold chords; it speaks at once and stops soon after you let go, and M4 opens the echo and a room around it. M1 tone, M2 width, M3 time, M4 space; hard notes and aftertouch open it, and the mod wheel adds vibrato.")
        .wave (A, "Pulse Width", 0.3f, 0.4f)
        .wave (B, "Pulse Width", 0.45f, 0.35f).tune (B, 0, 0, 6.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1)
        .filter (0, FT::LP12, 1800.0f, 0.1f, 0.0f, 0.4f)
        .lfo (1, LfoShape::sine(), Bars2, LfoMode::Trigger).lfoPhase (1, 0.25f).mod (M::Lfo2, cut (0), oct (0.4f))
        .env (0, 0.01f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .chorus (0.55f, 0.25f, 0.5f)
        .delay (EighthD, 0.22f, 0.1f).delayTone (300.0f, 4000.0f)
        .tape (0.04f, 0.02f, 0.3f, 0.0f, 0.25f)
        .reverb (0.05f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WIDTH").mod (M::Macro2, pid::ChorusDepth, 0.4f).mod (M::Macro2, fine (B), ct (8.0f))
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "r&b", "trap", "warm", "lush", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Halo Pad", "A glassy, lush pad for pluggnb: a sine lit by soft FM three octaves up, in a slow chorus with a quiet dotted-eighth echo behind it. Hold chords high on the keyboard; it speaks at once and stops soon after you let go, and M4 opens the echo and a room around it. M1 tone, M2 glass, M3 time, M4 space; hard notes are glassier, aftertouch lifts the glass, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.65f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 3)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .wave (C, "Triangle", 0.0f, 0.3f)
        .lfo (1, LfoShape::sine(), Bar1, LfoMode::Trigger).mod (M::Lfo2, xmodOf (A), 0.03f)
        .filter (0, FT::LP12, 2500.0f, 0.05f, 0.0f, 0.6f)
        .env (0, 0.01f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .chorus (0.4f, 0.2f, 0.5f)
        .delay (EighthD, 0.22f, 0.1f).delayTone (300.0f, 4000.0f)
        .tape (0.03f, 0.02f, 0.25f, 0.0f, 0.2f)
        .reverb (0.05f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.05f)
        .mod (M::Aftertouch, xmodOf (A), 0.05f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "GLASS").mod (M::Macro2, xmodOf (A), 0.08f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "r&b", "trap", "glassy", "lush", "fm", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Pad", "Velour Pad", "A soft, hollow, lush pad for pluggnb and R&B: a square low-passed round over a sine an octave below, turning slowly through a phaser and a chorus, with a quiet dotted-eighth echo. Hold chords; it speaks at once and stops soon after you let go, and M4 opens the echo and a room around it. M1 tone, M2 swirl, M3 time, M4 space; hard notes and aftertouch open it, and the mod wheel adds vibrato.")
        .wave (A, "Analog Square", 0.0f, 0.45f)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1)
        .filter (0, FT::LP24, 1200.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.01f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .phaser (0.3f, 0.2f, 0.3f, 1800.0f, 0.15f, 0.5f)
        .chorus (0.3f, 0.25f, 0.4f)
        .delay (EighthD, 0.22f, 0.1f).delayTone (300.0f, 4000.0f)
        .tape (0.04f, 0.02f, 0.3f, 0.0f, 0.25f)
        .reverb (0.05f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SWIRL").mod (M::Macro2, pid::PhaserDepth, 0.4f).mod (M::Macro2, pid::PhaserMix, 0.2f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::DelayMix, 0.2f).mod (M::Macro4, pid::ReverbMix, 0.2f)
        .tags ({ "r&b", "trap", "soft", "lush", "hollow", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    // =========================================================================================
    // Bells: speak within 10 ms, stop within 2.5 s; soft by tone and velocity
    // =========================================================================================
    b.add ("Bells", "Pale Bell", "A soft, glassy bell for pluggnb and trap melodies: a sine struck by FM at an uneven ratio that fades quickly, with a quiet glass partial two octaves up. Played lightly it is pale and round, played hard it rings glassier; single notes and thirds high up suit it best. M1 tone, M2 glass, M3 length, M4 space; the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2, 2, 20.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.02f)
        .env (1, 0.0f, 0.35f, 0.0f, 0.3f).mod (M::Env2, xmodOf (A), 0.15f)
        .wave (C, "Sine", 0.0f, 0.08f).tune (C, 2)
        .env (0, 0.001f, 1.6f, 0.0f, 0.5f)
        .voices (12)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .reverb (0.06f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::Velocity, level (C), 0.1f)
        .wheelVibrato (10.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.12f)
        .macro (1, "GLASS").mod (M::Macro2, level (C), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "trap", "r&b", "glassy", "soft", "dry", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Frost Chime", "A cold, glassy chime for pluggnb and trap: a sine ring-modulated by a partial at an uneven ratio, the ring strong at the strike and fading to the pure tone, with a short pitch drop at the front. Played lightly it is soft and muted, played hard it rings clear; play single notes and open fifths. M1 tone, M2 moves the ring partial, M3 length, M4 space; the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.7f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 5, 40.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::RM, XmodSrc::OscB, 0.05f)
        .env (1, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (2.0f)).mod (M::Env2, pitch (B), st (2.0f))
        .filter (0, FT::LP12, 1000.0f, 0.05f, 0.0f, 0.5f)
        .env (2, 0.0f, 0.8f, 0.0f, 0.3f).mod (M::Env3, cut (0), oct (2.0f)).mod (M::Env3, xmodOf (A), 0.5f)
        .env (0, 0.001f, 1.5f, 0.0f, 0.5f)
        .voices (12)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .reverb (0.06f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (1.2f))
        .wheelVibrato (10.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, xmodOf (A), 0.15f)
        .macro (1, "RING").mod (M::Macro2, pitch (B), st (1.5f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.09f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "trap", "r&b", "glassy", "metallic", "dry", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Drop Chime", "A round, glassy chime for pluggnb melodies that drops into each note from an octave up, over a sine with a soft FM edge. Played lightly the drop is a whisper, played hard it sparkles; play single notes and short phrases. M1 tone, M2 drop, M3 length, M4 space; the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.02f)
        .env (1, 0.0f, 0.03f, 0.0f, 0.03f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .env (2, 0.0f, 0.4f, 0.0f, 0.3f).mod (M::Env3, xmodOf (A), 0.1f)
        .env (0, 0.001f, 1.5f, 0.0f, 0.5f)
        .voices (12)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .reverb (0.06f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.1f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.03f)
        .wheelVibrato (10.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "DROP").mod (M::Macro2, envP (1, EnvP::Decay), 0.05f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "trap", "r&b", "glassy", "plucky", "dry", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Velvet Bell", "A dark, round bell for slow R&B and drill: a sine struck by a modulator an octave below it, so the strike is a low, soft thud of partials rather than a glint, warmed by tape. Played lightly it is almost a plain tone, played hard it rings darker and fuller; play single notes and slow thirds. M1 tone, M2 brings in a sine an octave below, M3 length, M4 space; the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.03f)
        .env (1, 0.0f, 0.5f, 0.0f, 0.3f).mod (M::Env2, xmodOf (A), 0.15f)
        .wave (C, "Sine", 0.0f, 0.0f).tune (C, -1)
        .filter (0, FT::LP12, 900.0f, 0.05f, 0.0f, 0.5f)
        .env (0, 0.001f, 1.6f, 0.0f, 0.5f)
        .voices (12)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.3f)
        .reverb (0.06f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .wheelVibrato (10.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, xmodOf (A), 0.12f)
        .macro (1, "WEIGHT").mod (M::Macro2, level (C), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.12f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "drill", "r&b", "dark", "warm", "dry", "fm", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Leads: speak within 20 ms, release under 0.3 s, stop within 1.5 s
    // =========================================================================================
    b.add ("Lead", "Silk Line", "A pure, smooth sine lead for pluggnb and R&B lines: a sine with a faint partial two octaves up that breathes a soft FM edge into each note and settles pure, warmed by tape, sliding 20 ms between overlapping notes. Play one note at a time and overlap them to slide; it stops a fifth of a second after you let go. M1 tone, M2 warmth, M3 length, M4 space; hard notes are brighter, aftertouch adds vibrato, and so does the mod wheel.")
        .wave (A, "Sine", 0.0f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.12f).tune (B, 2)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .env (1, 0.0f, 0.8f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.25f)
        .filter (0, FT::LP12, 3000.0f, 0.05f, 0.0f, 0.5f)
        .env (0, 0.004f, 0.6f, 0.85f, 0.18f)
        .mono (0.02f, true, true)
        .tape (0.02f, 0.02f, 0.35f, 0.0f, 0.2f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, level (B), 0.15f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.04f)
        .lfoHz (2, LfoShape::sine(), 5.2f, LfoMode::Trigger).mod (M::Lfo3, fine (A), ct (14.0f), M::Aftertouch).mod (M::Lfo3, fine (B), ct (14.0f), M::Aftertouch)
        .wheelVibrato (12.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, level (B), 0.2f)
        .macro (1, "WARMTH").mod (M::Macro2, pid::TapeSat, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "trap", "r&b", "clean", "smooth", "dry", "fm", "wavetable", "velocity", "aftertouch", "mod-wheel", "mono" });

    b.add ("Lead", "Breathy Line", "A soft, breathy lead for R&B and pluggnb: a triangle and a sine with a breath of air at the front of each note from the Breath sample, a short glide and a vibrato that comes in late. Play one note at a time; overlapping notes glide, and on an MPE controller sliding up a key breathes harder. M1 tone, M2 breath, M3 length, M4 space; hard notes and aftertouch are breathier, and the mod wheel adds vibrato.")
        .wave (A, "Triangle", 0.0f, 0.55f)
        .wave (B, "Sine", 0.0f, 0.45f)
        .sample (C, "Breath", 0.25f)
        .filter (0, FT::LP12, 2800.0f, 0.1f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.15f, 0.2f, 0.1f).mod (M::Env2, level (C), 0.2f)
        .env (0, 0.008f, 0.5f, 0.85f, 0.18f)
        .mono (0.04f, true, true)
        .autoVibrato (12.0f, 5.0f, 0.4f, 0.4f)
        .wheelVibrato (16.0f, 5.5f)
        .tape (0.02f, 0.02f, 0.25f, 0.0f, 0.2f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, level (C), 0.15f)
        .mod (M::Aftertouch, level (C), 0.15f)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, level (C), 0.2f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BREATH").mod (M::Macro2, level (C), 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "trap", "airy", "soft", "dry", "sample", "wavetable", "velocity", "aftertouch", "mod-wheel", "mpe", "mono" });

    b.add ("Lead", "Drift Porta", "A soft, warm mono lead for R&B and slow trap that glides into every note, played apart or together, over about a tenth of a second: a triangle-to-saw over a sine, lightly filtered. Play slow lines and let each note slide in from the last; it stops a fifth of a second after you let go. M1 tone, M2 warmth, M3 length, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Tri to Saw", 0.2f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.5f)
        .filter (0, FT::LP12, 2200.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.005f, 0.6f, 0.85f, 0.18f)
        .mono (0.09f, false, false)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.2f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.6f))
        .wheelVibrato (14.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "WARMTH").mod (M::Macro2, pid::TapeSat, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "trap", "soft", "warm", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel", "glide", "mono" });

    b.add ("Lead", "Round Line", "A round, hollow lead for R&B hooks and pluggnb: a soft square over a sine with a gentle formant in the middle, and vibrato that answers the player's hand. Play one note at a time; overlapping notes slide a little. M1 tone, M2 hollow, M3 length, M4 space; hard notes are brighter, aftertouch adds vibrato and opens it, and the mod wheel adds vibrato.")
        .wave (A, "Analog Square", 0.0f, 0.45f)
        .wave (B, "Sine", 0.0f, 0.55f)
        .filter (0, FT::LP12, 1200.0f, 0.1f, 0.0f, 0.5f)
        .filter (1, FT::Peak, 900.0f, 0.4f, 0.0f, 0.5f)
        .env (0, 0.004f, 0.5f, 0.85f, 0.18f)
        .mono (0.03f, true, true)
        .tape (0.03f, 0.02f, 0.3f, 0.0f, 0.2f)
        .reverb (0.06f, 1.2f, 0.5f, 0.6f).reverbTone (300.0f, 6500.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.5f))
        .lfoHz (2, LfoShape::sine(), 5.0f, LfoMode::Trigger).mod (M::Lfo3, fine (A), ct (14.0f), M::Aftertouch).mod (M::Lfo3, fine (B), ct (14.0f), M::Aftertouch)
        .wheelVibrato (14.0f, 5.5f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (B), -0.1f)
        .macro (1, "HOLLOW").mod (M::Macro2, reso (1), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "trap", "hollow", "warm", "dry", "wavetable", "velocity", "aftertouch", "mod-wheel", "mono" });

    // =========================================================================================
    // Vocal: vowel pads on the voice samples; speak within 60 ms, hold, stop within 1.5 s
    // =========================================================================================
    b.add ("Vocal", "Low Oohs", "Soft, close \"ooh\" voices for R&B hooks and slow hip-hop: the Ooh voices over a plain sine, rounded further by the Vowel effect, dry. Hold chords behind a vocal; they speak at once, hold, and stop half a second after you let go. M1 tone, M2 vowel, M3 time, M4 space; hard notes and aftertouch open the vowel, and the mod wheel adds vibrato.")
        .sample (A, "Choir Ooh", 0.6f)
        .wave (B, "Sine", 0.0f, 0.4f)
        .filter (0, FT::LP12, 3500.0f, 0.05f, 0.0f, 0.4f)
        .env (0, 0.012f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .vowel (3.5f, 0.4f, 0.0f, 0.25f, 0.1f, 0.0f, 0.5f)
        .tape (0.03f, 0.02f, 0.25f, 0.0f, 0.2f)
        .reverb (0.06f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, pid::VowelVowel, -0.15f)
        .mod (M::Aftertouch, pid::VowelVowel, -0.15f)
        .wheelVibrato (12.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "VOWEL").mod (M::Macro2, pid::VowelVowel, -0.12f).mod (M::Macro2, level (A), -0.2f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "r&b", "hip-hop", "soft", "smooth", "dry", "sample", "wavetable", "velocity", "aftertouch", "mod-wheel" });

    b.add ("Vocal", "Breath Ahs", "Airy, breathy \"ah\" voices for R&B and pluggnb: the Aah voices with breath in them over a soft sine, a formant stepping between two vowels in half notes, locked to the tempo. Hold chords; they speak at once, hold, and stop half a second after you let go. M1 tone, M2 breath, M3 time, M4 space; hard notes and aftertouch are breathier, and the mod wheel adds vibrato.")
        .sample (A, "Choir Aah", 0.55f)
        .sample (C, "Breath", 0.15f)
        .wave (B, "Sine", 0.0f, 0.4f)
        .filter (0, FT::LP12, 4000.0f, 0.05f, 0.0f, 0.4f)
        .env (0, 0.012f, 0.6f, 0.9f, 0.4f)
        .voices (8)
        .seq (0, { 0.0f, 1.0f }, Half).mod (M::Seq1, pid::VowelVowel, 0.15f)
        .vowel (0.5f, 0.4f, 0.0f, 0.3f, 0.0f, 0.0f, 0.5f)
        .tape (0.03f, 0.02f, 0.25f, 0.0f, 0.2f)
        .reverb (0.06f, 1.4f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, level (C), 0.1f)
        .mod (M::Aftertouch, level (C), 0.15f)
        .wheelVibrato (12.0f, 5.0f)
        .drift (0)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BREATH").mod (M::Macro2, level (C), 0.25f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "r&b", "trap", "airy", "soft", "dry", "sample", "sequencer", "wavetable", "velocity", "aftertouch", "mod-wheel" });
}

} // namespace cnoidal::bank
