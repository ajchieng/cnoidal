// Factory pack "Hip-Hop & R&B": sounds found in modern hip-hop and R&B, started at the user's
// request (2026-12-30) after they found the earlier packs too cinematic and dance-focused. It is
// written to docs/preset-style-guide.md: every sound answers velocity and the mod wheel, and none
// promises a real instrument (Rhodes, guitar, flute and strings roles are filled by synth sounds
// named for how they sound).
//
// First set: pads that are pure rather than buzzy (sines, triangles, odd harmonics, soft FM; no
// saws, no stacked detuned voices, no distortion), nearly dry (a small room or none at all), with
// record wear on every one: an even surface crackle from the Crackle noise (not the Vinyl sample,
// whose loud random pops the user asked to be rid of in Dust's Needle Drop), a slow random wow on
// the pitch, the very lows and highs trimmed by the EQ, and the mod wheel adding a faster flutter.
// The crackle is per note, as all noise in this synth is, so it is kept quiet: heard mostly in the
// gaps. Each pad's macros are CRACKLE, WOW (how far the pitch drifts), one of its own and AGE or
// TONE.
//
// The brief, one line per sound:
//   Pads     Worn Sine Pad (a sine and its octave), Old Pressing (two triangles beating in a
//            narrow, mid-forward band), Hollow Groove (odd harmonics only, mostly the third),
//            Settling Glint (an uneven FM glint at the start settling into a pure sine),
//            Turntable Sag (each released chord drops two semitones as it fades), Pure Fifths (a
//            sine, its fifth and a faint octave), Rounded Vowel (a closed vowel opening toward
//            "ah" with aftertouch), Airy Octaves (soft octaves slowly breathing), Soft Crest (a
//            sine whose peaks sharpen into cnoidal crests while held), Breathing Pad (1:1 FM
//            swelling from pure to softly bright and back)
//   Drill    Drill Glide Sub (a distorted sub that glides into every note and holds), Night Chime
//            (a dark FM chime with a dim echo), Shadow Choir (low ooh and ohh choirs over a sub),
//            Eerie Glide (a thin sine lead that slides, a creeping vibrato), Hollow Breath Lead (a
//            soft, rounded tone with a puff of air at every note)
//   Pluggnb  Sugar Bell (an octave FM shine over a triangle, chorused), Plugg Pulse Lead (a thin
//            pulse flicking down an octave into each note, gliding), Glassy Haze Chords (a rounded
//            tone with a chime at the front, wide chorus), Sparkle Arp (glassy pings up two
//            octaves in sixteenths), Chorus Glow Pad (a slowly sweeping pulse in a lush chorus),
//            Bouncy Pluck (a triangle flicking down an octave into a short note)
//   Quick    (after the user asked for presets without the slow attacks and long tails) Quick Wax
//            Pad (a sine with soft even harmonics), Warm Saw Pad (two saws under a low-pass that
//            takes the buzz away), Tremolo Wax Pad (pulsing in eighth notes), Pulse Comp Chords (a
//            narrow pulse with a round "bwop" at the start), Glass Comp Chords (a glass-like tone,
//            settling), Round Comp Chords (a sine with a soft twelfth and second octave), Crest
//            Comp Chords (soft cnoidal crests relaxing toward a sine)
//
// The user listened to the first 21 on 2026-12-30 and kept them all, and accepted the seven quick ones the same day.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addHipHopRnB (Bank& b)
{
    b.pack ("Hip-Hop & R&B");

    // =========================================================================================
    // Pure, dry pads with record wear
    // =========================================================================================
    b.add ("Pad", "Worn Sine Pad", "A plain sine pad on an old record: a pure tone with its octave above, a slow wow drifting the pitch, a little surface crackle and the very lows and highs trimmed, with almost no reverb. Hard notes bring the octave up; aftertouch swells it; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 octave, M4 age.")
        .wave (A, "Sine", 0.0f, 0.8f)
        .wave (B, "Sine", 0.0f, 0.22f).tune (B, 1)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel)
        .mod (M::Velocity, level (B), 0.15f)
        .amp (0.85f).mod (M::Aftertouch, pid::AmpLevel, 0.15f)
        .env (0, 0.6f, 1.0f, 1.0f, 1.4f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.08f, 1.2f, 0.4f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "OCTAVE").mod (M::Macro3, level (B), 0.3f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "soft", "smooth", "vintage", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Old Pressing", "A soft pad heard off a worn pressing: two triangles a few cents apart, gently beating, squeezed into a narrow band with the lows and highs cut and the middle pushed forward, over steady crackle and a slow wow, with no reverb. Hard notes and aftertouch open it; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 band, M4 tone.")
        .wave (A, "Triangle", 0.0f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, 0, 0, 6.0f)
        .noise (NoiseType::Crackle, 0.1f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.6f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (18.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (18.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 6.5f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel)
        .filter (0, FT::LP12, 2200.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.5f, 1.0f, 1.0f, 1.2f)
        .eq (-10.0f, 3.0f, -12.0f, 1200.0f, 250.0f, 3500.0f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "BAND").mod (M::Macro3, pid::EqLowGain, -0.2f).mod (M::Macro3, pid::EqHighGain, -0.15f)
        .macro (3, "TONE").mod (M::Macro4, cut (0), oct (1.5f))
        .tags ({ "lo-fi", "hip-hop", "vintage", "warm", "soft", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Hollow Groove", "A hollow, soft pad: only odd harmonics, mostly the fundamental and the third, so it sounds round and hollow with no buzz, on a slowly wowing record with a little crackle and almost no reverb. Aftertouch blooms more odd harmonics in; hard notes start a little brighter; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 bloom, M4 age.")
        .wave (A, "Odd Bloom", 0.12f, 0.85f)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.4f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.5f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel)
        .filter (0, FT::LP12, 2600.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Velocity, pos (A), 0.06f)
        .mod (M::Aftertouch, pos (A), 0.2f)
        .env (0, 0.7f, 1.0f, 1.0f, 1.3f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.06f, 1.0f, 0.35f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "BLOOM").mod (M::Macro3, pos (A), 0.2f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "hollow", "soft", "warm", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Settling Glint", "A pad that starts with a faint, glassy glint and settles into a pure sine: a quick touch of uneven FM on every chord fades within a second and a half, leaving clean tones on a slowly wowing record with a little crackle. Hard notes glint longer; aftertouch brings a little of the glint back; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 glint, M4 age.")
        .wave (A, "Sine", 0.0f, 0.85f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 9, 69.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .env (1, 0.001f, 1.5f, 0.0f, 1.0f).mod (M::Env2, xmodOf (A), 0.25f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.2f)
        .mod (M::Aftertouch, xmodOf (A), 0.08f)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.5f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel)
        .env (0, 0.3f, 1.0f, 1.0f, 1.3f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.1f, 1.4f, 0.4f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "GLINT").mod (M::Macro3, envP (1, EnvP::Decay), 0.3f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "glassy", "soft", "fm", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // Held, the two semitones the envelope adds cancel the oscillators' own -2; let go, the
    // envelope falls away over the release and the chord sinks with it.
    b.add ("Pad", "Turntable Sag", "A warm pad that sags when you let go, like a turntable slowing down: a triangle over a sine an octave below, steady while held, then each released chord drops two semitones as it fades. A slow wow and a little crackle run underneath, with no reverb. Hard notes and aftertouch open it; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 sag speed, M4 tone.")
        .wave (A, "Triangle", 0.0f, 0.65f).tune (A, 0, -2)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, -1, -2)
        .env (2, 0.0f, 0.0f, 1.0f, 1.4f)
        .modUni (M::Env3, pitch (A), st (2.0f)).modUni (M::Env3, pitch (B), st (2.0f))
        .noise (NoiseType::Crackle, 0.07f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.4f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (16.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (16.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel)
        .filter (0, FT::LP12, 1800.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.5f, 1.0f, 1.0f, 1.4f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "SAG SPEED").mod (M::Macro3, envP (2, EnvP::Release), -0.15f)
        .macro (3, "TONE").mod (M::Macro4, cut (0), oct (1.5f))
        .tags ({ "lo-fi", "hip-hop", "warm", "soft", "vintage", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Pure Fifths", "Open, pure fifths: every note is a sine with another a fifth above and a faint octave, the fifth a few cents off so it beats slowly, on a wowing record with a little crackle and almost no reverb. Hard notes bring the fifth forward; aftertouch brings the octave up; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 fifth, M4 age.")
        .wave (A, "Sine", 0.0f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, 0, 7, 3.0f)
        .wave (C, "Sine", 0.0f, 0.15f).tune (C, 1)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (20.0f), M::Macro2).mod (M::Lfo1, fine (C), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (C), ct (8.0f), M::ModWheel)
        .mod (M::Velocity, level (B), 0.15f)
        .mod (M::Aftertouch, level (C), 0.25f)
        .env (0, 0.6f, 1.0f, 1.0f, 1.4f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.08f, 1.2f, 0.4f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "FIFTH").mod (M::Macro3, level (B), 0.3f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "clean", "soft", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Rounded Vowel", "A soft, rounded pad with a faint closed vowel in it: a low, nasal tone with almost nothing on top, over a sine an octave below, that opens toward \"ah\" as you press into the keys, on a slowly wowing record with a little crackle. Hard notes start slightly more open; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 vowel, M4 age.")
        .wave (A, "Hum to Ah", 0.05f, 0.85f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, -1)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel)
        .filter (0, FT::LP12, 3000.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Velocity, pos (A), 0.08f)
        .mod (M::Aftertouch, pos (A), 0.4f)
        .env (0, 0.6f, 1.0f, 1.0f, 1.3f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.08f, 1.2f, 0.4f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "VOWEL").mod (M::Macro3, pos (A), 0.4f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "soft", "warm", "hollow", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Airy Octaves", "A light, airy pad of stacked octaves: a sine with soft octaves above it that slowly breathe brighter and darker, on a slowly wowing record with a little crackle and only a small room. Hard notes and aftertouch bring the upper octaves forward; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 air, M4 age.")
        .wave (A, "Sine Octaves", 0.1f, 0.8f)
        .lfoHz (2, LfoShape::sine(), 0.07f, LfoMode::Free).mod (M::Lfo3, pos (A), 0.05f)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel)
        .mod (M::Velocity, pos (A), 0.06f)
        .mod (M::Aftertouch, pos (A), 0.15f)
        .env (0, 0.8f, 1.0f, 1.0f, 1.5f)
        .eq (-6.0f, 0.0f, -6.0f, 1000.0f, 150.0f, 6000.0f)
        .reverb (0.1f, 1.5f, 0.45f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "AIR").mod (M::Macro3, pos (A), 0.2f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "airy", "soft", "dreamy", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Soft Crest", "A pure tone that slowly grows a crest: it starts as a plain sine and, over a few seconds of holding, its peaks sharpen into soft cnoidal crests that add a gentle warmth, on a wowing record with a little crackle and almost no reverb. Hard notes start further along; aftertouch opens it; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 crest, M4 age.")
        .wave (A, "Cnoidal", 0.0f, 0.85f)
        .env (3, 3.0f, 0.0f, 1.0f, 1.0f).modUni (M::Env4, pos (A), 0.07f)
        .mod (M::Velocity, pos (A), 0.02f)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel)
        .filter (0, FT::LP12, 2400.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.5f, 1.0f, 1.0f, 1.3f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.06f, 1.0f, 0.35f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "CREST").mod (M::Macro3, pos (A), 0.05f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "warm", "evolving", "cnoidal", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Breathing Pad", "A pad that breathes: a sine gently modulated by another at the same pitch, the amount rising and falling every few seconds so the tone swells from pure to softly bright and back, on a wowing record with a little crackle and almost no reverb. Hard notes breathe brighter; aftertouch holds it brighter; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 breath, M4 age.")
        .wave (A, "Sine", 0.0f, 0.85f)
        .wave (B, "Sine", 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.04f)
        .lfoHz (2, LfoShape::sine(), 0.18f, LfoMode::Free).modUni (M::Lfo3, xmodOf (A), 0.2f)
        .mod (M::Velocity, xmodOf (A), 0.04f)
        .mod (M::Aftertouch, xmodOf (A), 0.1f)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel)
        .env (0, 0.7f, 1.0f, 1.0f, 1.4f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.08f, 1.2f, 0.4f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "BREATH").mod (M::Macro3, xmodOf (A), 0.08f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "soft", "evolving", "fm", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Drill: a gliding sub, dark chimes, a low choir, thin and breathy leads
    // =========================================================================================
    b.add ("Bass", "Drill Glide Sub", "A distorted sub for drill slides: every note glides into the next over a fifth of a second, legato or not, and it holds as long as the key does. A knock at the front and a faint octave above make it read on small speakers. Hard notes are dirtier; the mod wheel opens it up. M1 drive, M2 octave, M3 tone, M4 short.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.15f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.03f, 0.0f, 0.03f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .filter (0, FT::LP24, 1400.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.001f, 1.5f, 0.75f, 0.25f)
        .mono (0.2f, true, false)
        .dist (DistType::HardClip, 0.35f, 0.5f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .macro (0, "DRIVE").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "OCTAVE").mod (M::Macro2, level (B), 0.25f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SHORT").mod (M::Macro4, envP (0, EnvP::Sustain), -0.5f)
        .tags ({ "hip-hop", "sub", "gritty", "deep", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Night Chime", "A dark, glassy chime for drill melodies: a high sine struck with a quick, uneven FM glint over a soft triangle an octave below, darkened, with a dim ping-pong echo and a modest room. Hard notes glint harder; the mod wheel lengthens the echoes. M1 glint, M2 echo, M3 tone, M4 space.")
        .wave (A, "Sine", 0.0f, 0.8f).tune (A, 1)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2, 9, 69.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .env (1, 0.001f, 0.35f, 0.0f, 0.3f).mod (M::Env2, xmodOf (A), 0.22f)
        .mod (M::Velocity, xmodOf (A), 0.04f)
        .wave (C, "Triangle", 0.0f, 0.3f)
        .filter (0, FT::LP12, 4500.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.001f, 1.8f, 0.0f, 1.2f).envShape (0, 0.0f, -0.3f, -0.4f)
        .delay (QuarterD, 0.35f, 0.2f, DelayMode::PingPong).delayTone (300.0f, 2500.0f)
        .mod (M::ModWheel, pid::DelayFb, 0.3f)
        .reverb (0.25f, 3.0f, 0.6f)
        .macro (0, "GLINT").mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayFb, 0.25f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "dark", "glassy", "eerie", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Vocal", "Shadow Choir", "A dark, low choir for drill: the ooh choir with the ohh choir an octave beneath it and a sine sub under both, darkened and close, swelling in over a second. Hard notes and aftertouch open it; the mod wheel adds a slow vibrato. M1 sub, M2 tone, M3 swell, M4 space.")
        .sample (A, "Choir Ooh", 0.7f)
        .sample (B, "Choir Ohh", 0.5f).tune (B, -1)
        .wave (C, "Sine", 0.0f, 0.25f).tune (C, -1)
        .filter (0, FT::LP12, 1300.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .wheelVibrato (15.0f, 4.5f)
        .env (0, 1.0f, 1.0f, 1.0f, 1.8f)
        .reverb (0.3f, 3.5f, 0.7f)
        .macro (0, "SUB").mod (M::Macro1, level (C), 0.3f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "SWELL").mod (M::Macro3, envP (0, EnvP::Attack), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "dark", "eerie", "deep", "sample", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Lead", "Eerie Glide", "A thin, eerie lead for drill counter-melodies: a sine with a faint triangle an octave up, sliding between overlapping notes, with a vibrato that creeps in on held notes and a dark echo. Hard notes and aftertouch bring the octave up; the mod wheel adds a faster vibrato. M1 octave, M2 vibrato, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.8f)
        .wave (B, "Triangle", 0.0f, 0.2f).tune (B, 1)
        .mono (0.15f)
        .lfoHz (0, LfoShape::sine(), 5.0f, LfoMode::Trigger).lfoFade (0, 0.4f, 0.8f)
        .mod (M::Lfo1, fine (A), ct (18.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (18.0f), M::Macro2)
        .wheelVibrato (25.0f, 5.5f)
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Velocity, level (B), 0.15f)
        .mod (M::Aftertouch, level (B), 0.2f)
        .env (0, 0.03f, 1.0f, 0.9f, 0.4f)
        .delay (QuarterD, 0.3f, 0.2f, DelayMode::PingPong).delayTone (300.0f, 3000.0f)
        .reverb (0.25f, 3.0f, 0.6f)
        .macro (0, "OCTAVE").mod (M::Macro1, level (B), 0.25f)
        .macro (1, "VIBRATO", 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "eerie", "smooth", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Lead", "Hollow Breath Lead", "A breathy, hollow lead for dark trap and drill melodies: a soft, rounded tone with a puff of air at the start of every note, a slow vibrato on held notes and a short room. Hard notes are breathier and brighter; aftertouch opens it; the mod wheel adds a faster vibrato. M1 breath, M2 tone, M3 vibrato, M4 space.")
        .wave (A, "Flute", 0.3f, 0.85f)
        .noise (NoiseType::Pink, 0.0f, 0.0f)
        .env (1, 0.01f, 0.15f, 0.08f, 0.2f).modUni (M::Env2, pid::NoiseLevel, 0.25f)
        .mod (M::Velocity, pid::NoiseLevel, 0.05f)
        .filter (0, FT::LP12, 3500.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .lfoHz (0, LfoShape::sine(), 5.2f, LfoMode::Trigger).lfoFade (0, 0.35f, 0.6f)
        .mod (M::Lfo1, fine (A), ct (14.0f), M::Macro3)
        .wheelVibrato (20.0f, 5.5f)
        .env (0, 0.06f, 1.0f, 0.9f, 0.3f)
        .mono (0.06f)
        .reverb (0.2f, 2.0f, 0.5f)
        .macro (0, "BREATH").mod (M::Macro1, pid::NoiseLevel, 0.15f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "VIBRATO", 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "airy", "hollow", "soft", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Pluggnb: sweet bells, bouncy leads and plucks, glassy chords, a sparkling arp, a glowing pad
    // =========================================================================================
    b.add ("Bells", "Sugar Bell", "A sweet, bright bell for pluggnb melodies: a sine struck with a quick octave FM shine over a soft triangle, in a wide chorus with a short echo and a small room. Hard notes shine brighter; the mod wheel adds a gentle vibrato. M1 shine, M2 body, M3 chorus, M4 space.")
        .wave (A, "Sine", 0.0f, 0.75f).tune (A, 1)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .env (1, 0.001f, 0.5f, 0.05f, 0.4f).mod (M::Env2, xmodOf (A), 0.18f)
        .mod (M::Velocity, xmodOf (A), 0.05f)
        .wave (C, "Triangle", 0.0f, 0.35f)
        .env (0, 0.001f, 1.2f, 0.12f, 0.6f)
        .wheelVibrato (15.0f, 5.5f)
        .chorus (0.45f, 0.8f, 0.5f)
        .delay (Eighth, 0.25f, 0.15f)
        .reverb (0.25f, 2.2f, 0.5f)
        .macro (0, "SHINE").mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "BODY").mod (M::Macro2, level (C), 0.3f)
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "pop", "bright", "glassy", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Plugg Pulse Lead", "A bouncy plugg lead: a thin pulse over a sine an octave down, flicking down from an octave above into every note and sliding between overlapping notes, in a chorus with a short echo. Hard notes flick for longer; aftertouch opens it; the mod wheel adds vibrato. M1 flick, M2 width, M3 tone, M4 echo.")
        .wave (A, "Pulse Width", 0.5f, 0.8f).tune (A, 1)
        .wave (B, "Sine", 0.0f, 0.55f)
        .env (1, 0.0005f, 0.035f, 0.0f, 0.03f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.1f)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .wheelVibrato (20.0f, 5.5f)
        .env (0, 0.003f, 0.8f, 0.6f, 0.25f)
        .mono (0.06f)
        .chorus (0.35f, 0.7f, 0.45f).delay (Eighth, 0.25f, 0.18f).reverb (0.18f, 2.0f)
        .macro (0, "FLICK").mod (M::Macro1, envP (1, EnvP::Decay), 0.15f)
        .macro (1, "WIDTH").mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "bright", "plucky", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Glassy Haze Chords", "Soft, glassy chords for pluggnb: a rounded tone with a gentle chime at the front of every chord, held and fading slowly, in a wide, slow chorus with a small room. Hard notes chime brighter; aftertouch opens them; the mod wheel adds a soft tremolo. M1 chime, M2 tone, M3 chorus, M4 space.")
        .wave (A, "Electric Piano", 0.2f, 0.8f)
        .env (1, 0.001f, 0.6f, 0.0f, 0.4f).mod (M::Env2, pos (A), 0.3f)
        .mod (M::Velocity, pos (A), 0.15f)
        .wave (B, "Sine", 0.0f, 0.25f).tune (B, -1)
        .filter (0, FT::LP12, 3500.0f, 0.05f, 0.0f, 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .lfoHz (0, LfoShape::sine(), 4.5f, LfoMode::Free)
        .amp (0.85f).modBi (M::Lfo1, pid::AmpLevel, 0.15f, M::ModWheel)
        .env (0, 0.005f, 2.5f, 0.4f, 0.8f)
        .chorus (0.5f, 0.4f, 0.55f)
        .reverb (0.22f, 2.2f, 0.5f)
        .macro (0, "CHIME").mod (M::Macro1, envP (1, EnvP::Decay), 0.3f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "pop", "soft", "glassy", "lush", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Arp", "Sparkle Arp", "A bright, glassy arpeggio for pluggnb: each held chord runs upward in sixteenths over two octaves, every note a short glass-like ping with a soft body, chorused, with an eighth-note echo. Hard notes ping brighter; aftertouch opens it; the mod wheel lengthens the notes. M1 length, M2 shine, M3 echo, M4 space.")
        .wave (A, "Glass", 0.2f, 0.9f)
        .wave (B, "Triangle", 0.0f, 0.45f)
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.3f, 0.0f, 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .arp (ArpMode::Up, Sixteenth, 0.5f, 2)
        .chorus (0.35f, 0.8f, 0.45f).delay (Eighth, 0.3f, 0.2f, DelayMode::PingPong).reverb (0.2f, 2.0f)
        .macro (0, "LENGTH").mod (M::Macro1, envP (0, EnvP::Decay), 0.3f)
        .macro (1, "SHINE").mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "pop", "bright", "glassy", "arp", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Chorus Glow Pad", "A warm, glowing pad for pluggnb: a pulse whose width slowly sweeps, softened by a low-pass and spread wide by a lush chorus, swelling in gently. Hard notes and aftertouch open it; the mod wheel speeds the sweep. M1 sweep, M2 tone, M3 chorus, M4 space.")
        .wave (A, "Pulse Width", 0.3f, 0.7f)
        .lfoHz (0, LfoShape::sine(), 0.25f, LfoMode::Free).mod (M::Lfo1, pos (A), 0.25f, M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 1.5f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, -1)
        .filter (0, FT::LP12, 2200.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.6f, 1.0f, 1.0f, 1.5f)
        .chorus (0.6f, 0.5f, 0.6f)
        .reverb (0.25f, 2.5f, 0.6f)
        .macro (0, "SWEEP", 0.6f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "warm", "lush", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pluck", "Bouncy Pluck", "A short, round, bouncy pluck for pluggnb: a triangle and a sine an octave up that flick down from an octave above into each note and die away quickly, chorused, with a short echo. Hard notes flick for longer; aftertouch opens it; the mod wheel lengthens the notes. M1 flick, M2 length, M3 tone, M4 echo.")
        .wave (A, "Triangle", 0.0f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 1)
        .env (1, 0.0005f, 0.05f, 0.0f, 0.04f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.1f)
        .filter (0, FT::LP12, 3500.0f, 0.1f, 0.0f, 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.004f, 0.4f, 0.0f, 0.2f).envShape (0, 0.0f, -0.3f, 0.0f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .chorus (0.35f, 0.8f, 0.45f).delay (Eighth, 0.25f, 0.15f).reverb (0.18f, 1.8f)
        .macro (0, "FLICK").mod (M::Macro1, envP (1, EnvP::Decay), 0.15f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.25f)
        .tags ({ "hip-hop", "pop", "plucky", "short", "soft", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Quick: pads and chords that speak the moment a key goes down and stop soon after it comes
    // up (attack under 10 ms, release about a third of a second), for playing in rhythm
    // =========================================================================================
    b.add ("Pad", "Quick Wax Pad", "A warm pad that speaks at once and stops soon after you let go: a sine with soft even harmonics above it, on a slowly wowing record with a little crackle and only a small room. Hard notes start warmer; aftertouch brings more harmonics in; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 warmth, M4 age.")
        .wave (A, "Even Bloom", 0.2f, 0.85f)
        .noise (NoiseType::Crackle, 0.07f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (20.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel)
        .filter (0, FT::LP12, 3000.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Velocity, pos (A), 0.08f)
        .mod (M::Aftertouch, pos (A), 0.15f)
        .env (0, 0.008f, 0.8f, 0.85f, 0.3f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.08f, 1.0f, 0.35f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "WARMTH").mod (M::Macro3, pos (A), 0.2f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "warm", "soft", "short", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Warm Saw Pad", "A warm, quick pad: two saws barely apart under a low-pass that takes away their buzz, speaking at once and stopping soon after you let go, on a wowing record with a little crackle. Hard notes and aftertouch open it; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 tone, M4 age.")
        .wave (A, "Analog Saw", 0.0f, 0.75f).unison (A, 2, 0.06f, 0.7f, 0.6f)
        .noise (NoiseType::Crackle, 0.07f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (16.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel)
        .filter (0, FT::LP24, 650.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.006f, 0.8f, 0.85f, 0.3f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.08f, 1.0f, 0.35f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "warm", "analog", "short", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Tremolo Wax Pad", "A quick pad that pulses in time: a triangle and a sine an octave up, rising and falling in eighth notes, speaking at once and stopping soon after you let go, on a wowing record with a little crackle. Hard notes bring the octave up; aftertouch opens it; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 pulse, M4 tone.")
        .wave (A, "Triangle", 0.0f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 1)
        .lfo (2, LfoShape::sine(), Eighth, LfoMode::Trigger)
        .amp (0.8f).modBi (M::Lfo3, pid::AmpLevel, 0.25f, M::Macro3)
        .noise (NoiseType::Crackle, 0.07f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (18.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (18.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel)
        .filter (0, FT::LP12, 2400.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Velocity, level (B), 0.15f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.008f, 0.8f, 0.85f, 0.3f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.08f, 1.0f, 0.35f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "PULSE", 0.7f)
        .macro (3, "TONE").mod (M::Macro4, cut (0), oct (1.5f))
        .tags ({ "lo-fi", "hip-hop", "rhythmic", "soft", "short", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Pulse Comp Chords", "Soft, quick chords for comping: a narrow pulse over a sine an octave down, with a round \"bwop\" as a low-pass opens and settles at the start of every chord, holding while you hold and stopping soon after. A light chorus, a little crackle, a small room. Hard notes open it further; aftertouch opens it while held; the mod wheel adds a slow vibrato. M1 bwop, M2 tone, M3 chorus, M4 crackle.")
        .wave (A, "Pulse Width", 0.55f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, -1)
        .filter (0, FT::LP12, 900.0f, 0.15f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .wheelVibrato (15.0f, 5.0f)
        .noise (NoiseType::Crackle, 0.05f, 0.0f, true)
        .env (0, 0.004f, 0.9f, 0.7f, 0.25f)
        .chorus (0.25f, 0.6f, 0.4f)
        .reverb (0.1f, 1.2f, 0.4f)
        .macro (0, "BWOP").mod (M::Macro1, envP (1, EnvP::Decay), 0.2f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "CRACKLE").mod (M::Macro4, pid::NoiseLevel, 0.2f)
        .tags ({ "lo-fi", "hip-hop", "soft", "short", "warm", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Glass Comp Chords", "Quick, glassy chords: a glass-like tone over a sine an octave down, speaking at once, settling a little and stopping soon after you let go, in a light chorus and a small room. Hard notes are brighter; aftertouch opens them; the mod wheel adds a soft tremolo. M1 shine, M2 tone, M3 chorus, M4 space.")
        .wave (A, "Glass", 0.1f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, -1)
        .filter (0, FT::LP12, 4000.0f, 0.05f, 0.0f, 0.4f)
        .mod (M::Velocity, pos (A), 0.12f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .lfoHz (0, LfoShape::sine(), 4.5f, LfoMode::Free)
        .amp (0.85f).modBi (M::Lfo1, pid::AmpLevel, 0.15f, M::ModWheel)
        .env (0, 0.003f, 1.0f, 0.5f, 0.3f)
        .chorus (0.3f, 0.6f, 0.45f)
        .reverb (0.12f, 1.4f, 0.45f)
        .macro (0, "SHINE").mod (M::Macro1, pos (A), 0.25f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "hip-hop", "pop", "glassy", "short", "soft", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Round Comp Chords", "Round, instant chords: a sine with a soft twelfth and a fainter second octave above it, speaking the moment you press and stopping as soon as you let go, on a wowing record with a little crackle. Hard notes bring the twelfth up; aftertouch brings the octave up; the mod wheel adds a faster flutter. M1 crackle, M2 wow, M3 twelfth, M4 age.")
        .wave (A, "Sine", 0.0f, 0.75f)
        .wave (B, "Sine", 0.0f, 0.25f).tune (B, 1, 7)
        .wave (C, "Sine", 0.0f, 0.12f).tune (C, 2)
        .noise (NoiseType::Crackle, 0.06f, 0.0f, true)
        .lfoHz (0, LfoShape::sine(), 0.45f, LfoMode::Free).lfoRandom (0, true)
        .mod (M::Lfo1, fine (A), ct (16.0f), M::Macro2).mod (M::Lfo1, fine (B), ct (16.0f), M::Macro2).mod (M::Lfo1, fine (C), ct (16.0f), M::Macro2)
        .lfoHz (1, LfoShape::sine(), 7.0f, LfoMode::Free).lfoRandom (1, true)
        .mod (M::Lfo2, fine (A), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (B), ct (8.0f), M::ModWheel).mod (M::Lfo2, fine (C), ct (8.0f), M::ModWheel)
        .mod (M::Velocity, level (B), 0.15f)
        .mod (M::Aftertouch, level (C), 0.2f)
        .env (0, 0.003f, 0.5f, 0.9f, 0.2f)
        .eq (-6.0f, 0.0f, -9.0f, 1000.0f, 150.0f, 5000.0f)
        .reverb (0.08f, 1.0f, 0.35f)
        .macro (0, "CRACKLE").mod (M::Macro1, pid::NoiseLevel, 0.2f)
        .macro (1, "WOW", 0.5f)
        .macro (2, "TWELFTH").mod (M::Macro3, level (B), 0.3f)
        .macro (3, "AGE").mod (M::Macro4, pid::EqHighGain, -0.3f)
        .tags ({ "lo-fi", "hip-hop", "clean", "short", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Crest Comp Chords", "Quick chords with a soft crest at the front: each chord starts with gently sharpened cnoidal peaks that relax toward a sine within half a second, then holds and stops soon after you let go, with a light chorus and a little crackle. Hard notes start sharper; aftertouch opens them; the mod wheel adds a slow vibrato. M1 crest, M2 tone, M3 chorus, M4 crackle.")
        .wave (A, "Cnoidal", 0.03f, 0.85f)
        .env (1, 0.0f, 0.5f, 0.0f, 0.3f).modUni (M::Env2, pos (A), 0.04f)
        .mod (M::Velocity, pos (A), 0.02f)
        .filter (0, FT::LP12, 3000.0f, 0.05f, 0.0f, 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .wheelVibrato (15.0f, 5.0f)
        .noise (NoiseType::Crackle, 0.05f, 0.0f, true)
        .env (0, 0.004f, 0.8f, 0.75f, 0.25f)
        .chorus (0.25f, 0.6f, 0.4f)
        .reverb (0.1f, 1.2f, 0.4f)
        .macro (0, "CREST").mod (M::Macro1, pos (A), 0.04f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "CRACKLE").mod (M::Macro4, pid::NoiseLevel, 0.2f)
        .tags ({ "lo-fi", "hip-hop", "short", "warm", "cnoidal", "wavetable", "velocity", "mod-wheel", "aftertouch" });
}
} // namespace cnoidal::bank
