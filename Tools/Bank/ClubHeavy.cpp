// Factory pack "Club & Heavy": house, techno and garage chords, drum and bass and dubstep leads,
// a few growling and bouncing basses, short techno plucks and two club pads. It is written to
// docs/preset-style-guide.md: every sound answers velocity, most answer the mod wheel and about
// half answer aftertouch (two are MPE), and none promises a real instrument. It also plays parts
// of the engine no sound used yet: the Ladder BP12 filter and the Donk table, plus the Ring Metal,
// Gauss Pulse, Vowel Shift and Data Steps tables where they fit.
//
// The brief, one line per sound:
//   Chords   Detroit Stab (a bright pulse and saw stab with a room), Hardcore Stab (octave saws,
//            hard-clipped, a blip from above), Deep House Chord (soft octave sines with an edge
//            the wheel adds), Filter Disco (a resonant low-pass the wheel throws open, a quarter
//            note pump), Band Chord (chords through a resonant ladder band-pass that drifts),
//            Two Step Chord (a rounded FM chord with a swung echo), Squelch Chords (acid
//            resonance on chords), Crushed Chords (bit-crushed squares and digital steps), Sinking
//            Stab (the pitch sinks a little as the stab dies)
//   Leads    Ring Lead (a saw ring-modulated, the wheel sweeps the ratio), Liquid Glide (a soft
//            gliding lead for liquid drum and bass), Formant Screech (a synced vowel screech, MPE),
//            Bleep Lead (a pure square bleep over its octave), Hardstyle Lead (clipped stacked
//            saws), Dub Siren (an LFO siren into a long echo), Tearing Lead (FM feedback that tears
//            under pressure), Talking Ladder (a ladder band-pass that talks)
//   Basses   Bassline Bounce (the Donk table, an octave flick on every note), Riddim Square (a
//            square chopped in triplets over a steady sine), Comb Growl (a neuro table through a
//            comb that follows the key), Index Growl (live FM whose index wobbles)
//   Plucks   Techno Blip (a ladder band-pass blip), Shuffle Pluck (a soft pulse with a swung
//            echo), Clipped Pluck (a hard-clipped square tick), Metal Tick (ring metal, very short)
//   Pads     Warehouse Haze (dark detuned saws and noise, slowly opening), Afterhours Pad (a deep
//            house pulse pad, MPE)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addClubHeavy (Bank& b)
{
    b.pack ("Club & Heavy");

    // =========================================================================================
    // Chords
    // =========================================================================================
    b.add ("Chords", "Detroit Stab", "A bright techno chord stab: a narrow pulse and a saw through a snappy low-pass, thinned at the bottom, in a small room. Hard notes open it; the mod wheel narrows the pulse and aftertouch opens it while held. M1 cutoff, M2 length, M3 width, M4 room.")
        .wave (A, "Pulse Width", 0.35f).unison (A, 2, 0.08f, 0.7f, 0.7f)
        .wave (B, "Saw", 0.0f, 0.5f).tune (B, 0, 0, -8.0f)
        .filter (0, FT::LP12, 1800.0f, 0.35f, 0.1f, 0.4f)
        .filter (1, FT::HP12, 180.0f, 0.1f)
        .env (1, 0.001f, 0.22f, 0.15f, 0.2f).mod (M::Env2, cut (0), oct (2.5f))
        .mod (M::Velocity, cut (0), oct (1.2f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::ModWheel, pos (A), 0.4f)
        .env (0, 0.001f, 0.3f, 0.2f, 0.18f)
        .reverb (0.18f, 1.2f, 0.4f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f).mod (M::Macro2, envP (0, EnvP::Sustain), 0.3f)
        .macro (2, "WIDTH").mod (M::Macro3, pos (A), 0.4f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "techno", "house", "bright", "punchy", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Hardcore Stab", "An early rave chord stab: octave-stacked saws and a square an octave up, hard-clipped, with a blip from above on hard notes. The mod wheel clips it harder. M1 clip, M2 blip, M3 length, M4 cutoff.")
        .wave (A, "Octave Saw", 0.6f).unison (A, 3, 0.15f, 0.7f, 0.8f)
        .wave (B, "Square", 0.0f, 0.4f).tune (B, 1)
        .env (1, 0.0f, 0.04f, 0.0f, 0.05f)
        .mod (M::Env2, pitch (A), st (4.0f), M::Velocity).mod (M::Env2, pitch (B), st (4.0f), M::Velocity)
        .filter (0, FT::LP24, 5000.0f, 0.2f, 0.0f, 0.3f)
        .env (2, 0.001f, 0.3f, 0.3f, 0.2f).mod (M::Env3, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::HardClip, 0.45f, 0.7f, 0.8f)
        .mod (M::ModWheel, pid::DistDrive, 0.4f)
        .env (0, 0.001f, 0.4f, 0.1f, 0.2f)
        .delay (Eighth, 0.25f, 0.12f).reverb (0.15f, 1.5f)
        .macro (0, "CLIP").mod (M::Macro1, pid::DistDrive, 0.5f)
        .macro (1, "BLIP").mod (M::Macro2, envP (1, EnvP::Decay), 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.4f)
        .macro (3, "CUTOFF").mod (M::Macro4, cut (0), oct (2.0f))
        .tags ({ "techno", "aggressive", "bright", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Deep House Chord", "Soft, rounded deep house chords: stacked octave sines with a quiet saw edge under a gentle low-pass, chorused. Hard notes open it a little; the mod wheel brings the edge up. M1 tone, M2 edge, M3 length, M4 space.")
        .wave (A, "Sine Octaves", 0.4f)
        .wave (B, "Analog Saw", 0.3f, 0.35f).tune (B, 0, 0, 6.0f)
        .filter (0, FT::LP12, 1400.0f, 0.2f, 0.0f, 0.4f)
        .env (1, 0.005f, 0.5f, 0.3f, 0.4f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, level (B), 0.4f)
        .env (0, 0.004f, 0.8f, 0.5f, 0.45f)
        .chorus (0.4f, 0.35f, 0.5f).reverb (0.25f, 2.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "EDGE").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.3f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "house", "warm", "soft", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Filter Disco", "Filtered disco-house chords: saws over a square an octave down, through a resonant low-pass the mod wheel throws wide open, a slow phaser, and a pump on every beat. Hard notes and aftertouch open it too. M1 filter, M2 pump, M3 phaser, M4 resonance.")
        .wave (A, "Saw").unison (A, 3, 0.12f, 0.7f, 0.8f)
        .wave (B, "Square", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 700.0f, 0.45f, 0.2f, 0.3f)
        .mod (M::ModWheel, cut (0), oct (4.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .lfo (0, LfoShape::attackSwell(), Quarter, LfoMode::Free)
        .amp (0.6f).modUni (M::Lfo1, pid::AmpLevel, 0.4f, M::Macro2)
        .env (0, 0.003f, 0.6f, 0.8f, 0.3f)
        .phaser (0.35f, 0.3f, 0.6f, 900.0f, 0.4f)
        .macro (0, "FILTER").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "PUMP", 0.6f)
        .macro (2, "PHASER").mod (M::Macro3, pid::PhaserMix, 0.4f)
        .macro (3, "RES").mod (M::Macro4, reso (0), 0.35f)
        .tags ({ "house", "warm", "analog", "rhythmic", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Band Chord", "Techno chords through a resonant ladder band-pass: a hollow, nasal band that drifts slowly by itself. The mod wheel moves the band up, aftertouch sharpens it, hard notes start brighter. M1 centre, M2 resonance, M3 drift speed, M4 echo.")
        .wave (A, "Analog Saw", 0.5f).unison (A, 2, 0.1f, 0.7f, 0.7f)
        .wave (B, "Pulse Width", 0.5f, 0.5f).tune (B, 0, 0, -5.0f)
        .filter (0, FT::LadderBP12, 900.0f, 0.55f, 0.25f, 0.3f)
        .lfoHz (0, LfoShape::triangle(), 0.12f, LfoMode::Free).mod (M::Lfo1, cut (0), oct (0.8f))
        .env (1, 0.002f, 0.3f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (2.5f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, reso (0), 0.3f)
        .env (0, 0.004f, 1.2f, 0.7f, 0.4f)
        .delay (QuarterD, 0.4f, 0.2f).delayTone (250.0f, 3000.0f).reverb (0.2f, 2.5f)
        .macro (0, "CENTRE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "RES").mod (M::Macro2, reso (0), 0.35f)
        .macro (2, "DRIFT").mod (M::Macro3, lfoRate (0), rateX2 * 3.0f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayFb, 0.3f)
        .tags ({ "techno", "hollow", "evolving", "analog", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Two Step Chord", "Rounded garage chords from a two-operator FM table: woody and short, brighter on the attack and the harder you play, with a swung echo behind. The mod wheel brightens the whole note. M1 bright, M2 length, M3 echo, M4 soft.")
        .wave (A, "FM 2-1", 0.25f)
        .wave (B, "Triangle", 0.0f, 0.35f).tune (B, 0, 0, 7.0f)
        .env (1, 0.001f, 0.15f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.35f, M::Velocity)
        .mod (M::Velocity, pos (A), 0.15f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.002f, 0.45f, 0.25f, 0.25f)
        .chorus (0.25f, 0.8f, 0.3f)
        .delay (EighthD, 0.3f, 0.18f)
        .macro (0, "BRIGHT").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.25f).mod (M::Macro2, envP (0, EnvP::Sustain), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SOFT").mod (M::Macro4, cut (0), -oct (1.5f))
        .tags ({ "house", "warm", "plucky", "short", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Squelch Chords", "Acid house chords: saws over a square an octave down, through a driven ladder that squelches on every chord. Hard notes squelch harder; the mod wheel adds resonance and aftertouch opens it. M1 squelch, M2 snap, M3 cutoff, M4 drive.")
        .wave (A, "Saw").unison (A, 2, 0.08f, 0.7f, 0.7f)
        .wave (B, "Square", 0.0f, 0.45f).tune (B, -1)
        .filter (0, FT::LadderLP24, 450.0f, 0.72f, 0.35f, 0.4f)
        .env (1, 0.001f, 0.18f, 0.1f, 0.15f).mod (M::Env2, cut (0), oct (3.0f), M::Velocity)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, reso (0), 0.2f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .dist (DistType::Tube, 0.3f, 0.6f)
        .env (0, 0.002f, 0.5f, 0.4f, 0.2f)
        .delay (Eighth, 0.3f, 0.15f)
        .macro (0, "SQUELCH").mod (M::Macro1, reso (0), 0.25f)
        .macro (1, "SNAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.5f)
        .tags ({ "house", "dirty", "analog", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Chords", "Crushed Chords", "Electro chords from squares and a stepped digital table, bit-crushed: grittier the harder you play, and the mod wheel crushes them further. M1 crush, M2 steps, M3 cutoff, M4 length.")
        .wave (A, "Square").unison (A, 2, 0.07f, 0.7f, 0.6f)
        .wave (B, "Data Steps", 0.4f, 0.5f)
        .filter (0, FT::LP24, 4000.0f, 0.15f, 0.0f, 0.3f)
        .env (1, 0.001f, 0.25f, 0.2f, 0.2f).mod (M::Env2, cut (0), oct (1.5f))
        .dist (DistType::Bitcrush, 0.35f, 0.7f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .mod (M::ModWheel, pid::DistDrive, 0.4f)
        .env (0, 0.002f, 0.5f, 0.5f, 0.2f)
        .macro (0, "CRUSH").mod (M::Macro1, pid::DistDrive, 0.5f)
        .macro (1, "STEPS").mod (M::Macro2, pos (B), 0.5f)
        .macro (2, "CUTOFF").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "LENGTH").mod (M::Macro4, envP (0, EnvP::Decay), 0.25f).mod (M::Macro4, envP (0, EnvP::Sustain), 0.3f)
        .tags ({ "electro", "techno", "digital", "gritty", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Chords", "Sinking Stab", "A dark chord stab whose pitch sinks a little as it dies, as if the tape were slowing. Hard notes open the filter; the mod wheel opens it further. M1 sink, M2 cutoff, M3 length, M4 space.")
        .wave (A, "Saw").unison (A, 3, 0.15f, 0.7f, 0.8f)
        .wave (B, "Analog Square", 0.5f, 0.5f)
        .env (2, 0.45f, 0.0f, 1.0f, 0.3f).envShape (2, 0.4f, 0.0f, 0.0f)
        .modUni (M::Env3, pitch (A), -st (2.0f), M::Macro1).modUni (M::Env3, pitch (B), -st (2.0f), M::Macro1)
        .filter (0, FT::LP24, 2500.0f, 0.2f, 0.0f, 0.3f)
        .env (1, 0.001f, 0.3f, 0.2f, 0.25f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .env (0, 0.001f, 0.6f, 0.0f, 0.25f)
        .reverb (0.25f, 2.5f)
        .macro (0, "SINK", 0.6f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "dubstep", "dark", "unison", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Leads
    // =========================================================================================
    b.add ("Lead", "Ring Lead", "A saw ring-modulated by a sine a fifth above: hollow and metallic. The mod wheel sweeps the sine's pitch for a clanging sweep; aftertouch and hard notes ring harder. M1 ring, M2 ratio, M3 tone, M4 echo.")
        .wave (A, "Saw", 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 0, 7)
        .xmod (A, XmodMode::RM, XmodSrc::OscB, 0.55f)
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .mod (M::Aftertouch, xmodOf (A), 0.3f)
        .mod (M::ModWheel, pitch (B), st (12.0f))
        .filter (0, FT::LP24, 5000.0f, 0.2f, 0.0f, 0.4f)
        .env (0, 0.004f, 0.4f, 0.85f, 0.2f)
        .mono (0.05f)
        .dist (DistType::SoftClip, 0.2f, 0.5f)
        .delay (EighthD, 0.3f, 0.18f)
        .macro (0, "RING").mod (M::Macro1, xmodOf (A), 0.3f)
        .macro (1, "RATIO").mod (M::Macro2, pitch (B), st (5.0f))
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (2.0f))
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "techno", "metallic", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Lead", "Liquid Glide", "A soft lead for liquid drum and bass: a triangle that leans toward a saw the harder you play, gliding between overlapping notes, a breath of noise, a slow vibrato that fades in and a long echo. Aftertouch adds vibrato; the mod wheel brightens it. M1 shape, M2 breath, M3 echo, M4 space.")
        .wave (A, "Tri to Saw", 0.1f)
        .wave (B, "Sine", 0.0f, 0.15f).tune (B, 1)
        .mod (M::Velocity, pos (A), 0.25f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .noise (NoiseType::Pink, 0.04f)
        .filter (0, FT::LP12, 3500.0f, 0.1f, 0.0f, 0.5f)
        .mono (0.09f)
        .lfoHz (0, LfoShape::sine(), 5.2f, LfoMode::Trigger)
        .mod (M::Lfo1, fine (A), ct (25.0f), M::Aftertouch).mod (M::Lfo1, fine (B), ct (25.0f), M::Aftertouch)
        .autoVibrato (10.0f, 5.0f, 0.4f, 0.6f)
        .env (0, 0.02f, 0.6f, 0.85f, 0.35f)
        .delay (QuarterD, 0.4f, 0.22f).delayTone (300.0f, 4000.0f).reverb (0.3f, 3.5f)
        .macro (0, "SHAPE").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "BREATH").mod (M::Macro2, pid::NoiseLevel, 0.15f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "dnb", "soft", "smooth", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Lead", "Formant Screech", "A dubstep screech: a vowel table, synced and hard-clipped, its vowel talking in eighths. MPE: sliding up the key moves the vowel and pressing syncs it harder. On an ordinary keyboard the mod wheel moves the vowel and aftertouch syncs. M1 vowel, M2 sync, M3 talk, M4 clip.")
        .wave (A, "Vowel Shift", 0.3f).unison (A, 3, 0.1f, 0.7f, 0.5f)
        .warp (A, WarpMode::Sync, 0.2f)
        .wave (B, "Saw", 0.0f, 0.4f).tune (B, -1)
        .set (pid::MpeOn, 1.0f)
        .lfo (0, LfoShape::triangle(), Eighth, LfoMode::Trigger).mod (M::Lfo1, pos (A), 0.3f, M::Macro3)
        .mod (M::Slide, pos (A), 0.4f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .mod (M::Aftertouch, warpOf (A), 0.4f)
        .mod (M::Velocity, warpOf (A), 0.2f)
        .filter (0, FT::HP12, 250.0f, 0.1f)
        .filter (1, FT::LP24, 4500.0f, 0.2f, 0.0f, 0.4f)
        .dist (DistType::HardClip, 0.3f, 0.6f, 0.6f)
        .env (0, 0.003f, 0.4f, 0.9f, 0.2f)
        .mono (0.05f)
        .macro (0, "VOWEL").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "SYNC").mod (M::Macro2, warpOf (A), 0.4f)
        .macro (2, "TALK", 0.6f)
        .macro (3, "CLIP").mod (M::Macro4, pid::DistDrive, 0.5f)
        .tags ({ "dubstep", "aggressive", "gritty", "warp", "unison", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity" });

    b.add ("Lead", "Bleep Lead", "A pure square bleep over a sine an octave down, short and clean, with an echo: for bleep techno and electro lines. Hard notes are brighter; the mod wheel holds the notes longer. M1 length, M2 sub, M3 echo, M4 tone.")
        .wave (A, "Square", 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.7f).tune (B, -1)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.5f))
        .env (0, 0.001f, 0.3f, 0.45f, 0.1f)
        .mod (M::ModWheel, envP (0, EnvP::Sustain), 0.5f)
        .mono (0.0f, false)
        .delay (Eighth, 0.35f, 0.2f)
        .macro (0, "LENGTH").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "SUB").mod (M::Macro2, level (B), 0.4f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "TONE").mod (M::Macro4, cut (0), -oct (1.5f))
        .tags ({ "techno", "electro", "clean", "short", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Hardstyle Lead", "A hard dance lead: a wide stack of saws hard-clipped into a scream, with a twelve-semitone pitch bend. The mod wheel adds the octave above; aftertouch drives it harder; hard notes are brighter. M1 detune, M2 drive, M3 octave, M4 space.")
        .wave (A, "Saw").unison (A, 7, 0.35f, 0.75f, 1.0f)
        .wave (B, "Saw", 0.0f, 0.0f).tune (B, 1).unison (B, 3, 0.2f)
        .mod (M::ModWheel, level (B), 0.5f)
        .filter (0, FT::LP24, 7000.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::HardClip, 0.6f, 0.8f, 0.7f)
        .mod (M::Aftertouch, pid::DistDrive, 0.3f)
        .env (0, 0.003f, 0.5f, 0.9f, 0.3f)
        .mono (0.06f)
        .bend (12)
        .delay (Quarter, 0.25f, 0.15f).reverb (0.3f, 3.0f)
        .macro (0, "DETUNE").mod (M::Macro1, detuneOf (A), 0.3f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "OCTAVE").mod (M::Macro3, level (B), 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "aggressive", "bright", "detuned", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Lead", "Dub Siren", "A siren: a triangle and a square whose pitch swings up and down, into a long, dark ping-pong echo and tape drive. Hard notes swing wider; the mod wheel speeds the swing. M1 speed, M2 feedback, M3 echo tone, M4 drive.")
        .wave (A, "Triangle", 0.0f, 0.7f)
        .wave (B, "Square", 0.0f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 2.0f, LfoMode::Trigger)
        .mod (M::Lfo1, pitch (A), st (6.0f), M::Velocity).mod (M::Lfo1, pitch (B), st (6.0f), M::Velocity)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.0f)
        .filter (0, FT::LP12, 3000.0f, 0.15f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .dist (DistType::Tape, 0.3f, 0.5f)
        .env (0, 0.01f, 0.5f, 0.9f, 0.4f)
        .mono (0.0f, false)
        .delay (QuarterD, 0.6f, 0.35f).delayTone (400.0f, 2500.0f)
        .macro (0, "SPEED").mod (M::Macro1, lfoRate (0), rateX2 * 2.0f)
        .macro (1, "FEEDBACK").mod (M::Macro2, pid::DelayFb, 0.2f)
        .macro (2, "ECHO TONE").mod (M::Macro3, pid::DelayHighCut, 0.3f)
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.4f)
        .tags ({ "dnb", "dirty", "wavetable", "velocity", "mod-wheel" });

    b.add ("Lead", "Tearing Lead", "A lead from the FM feedback table: smooth when touched lightly, tearing toward a ragged saw as you press into the key or raise the mod wheel, with a folder on top. M1 tear, M2 fold, M3 stutter, M4 sub.")
        .wave (A, "FM Feedback", 0.15f)
        .wave (B, "Square", 0.0f, 0.35f).tune (B, -1)
        .mod (M::Aftertouch, pos (A), 0.6f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .mod (M::Velocity, pos (A), 0.15f)
        .lfo (0, LfoShape::square(), Sixteenth, LfoMode::Trigger).mod (M::Lfo1, pos (A), 0.25f, M::Macro3)
        .filter (0, FT::LP24, 5000.0f, 0.2f, 0.0f, 0.4f)
        .dist (DistType::Fold, 0.2f, 0.5f)
        .env (0, 0.003f, 0.4f, 0.9f, 0.2f)
        .mono (0.04f)
        .macro (0, "TEAR").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "FOLD").mod (M::Macro2, pid::DistDrive, 0.5f)
        .macro (2, "STUTTER")
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.4f)
        .tags ({ "dubstep", "aggressive", "digital", "wavetable", "aftertouch", "mod-wheel", "velocity" });

    b.add ("Lead", "Talking Ladder", "A lead through a resonant ladder band-pass that opens and closes on every note, so it seems to talk. Aftertouch and the mod wheel push the band up; hard notes start higher. M1 centre, M2 resonance, M3 talk length, M4 drive.")
        .wave (A, "Saw").unison (A, 2, 0.08f, 0.7f, 0.5f)
        .wave (B, "Square", 0.0f, 0.4f).tune (B, 0, 0, 7.0f)
        .filter (0, FT::LadderBP12, 700.0f, 0.7f, 0.3f, 0.6f)
        .env (1, 0.02f, 0.35f, 0.3f, 0.2f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (0.7f))
        .dist (DistType::Tube, 0.3f, 0.6f)
        .env (0, 0.004f, 0.5f, 0.85f, 0.2f)
        .mono (0.07f)
        .delay (EighthD, 0.3f, 0.15f)
        .macro (0, "CENTRE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "RES").mod (M::Macro2, reso (0), 0.25f)
        .macro (2, "TALK").mod (M::Macro3, envP (1, EnvP::Decay), 0.2f)
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.4f)
        .tags ({ "electro", "hollow", "analog", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Basses
    // =========================================================================================
    b.add ("Bass", "Bassline Bounce", "A bouncy bass for bassline house from the donk table: hollow and short, with a quick octave flick at the front of every note. Hard notes flick harder and sound brighter; the mod wheel brightens it too. M1 flick, M2 tone, M3 length, M4 drive.")
        .wave (A, "Donk", 0.3f).phase (A, 0.0f, 0.0f)
        .env (1, 0.0f, 0.05f, 0.0f, 0.03f).mod (M::Env2, pitch (A), st (12.0f), M::Velocity)
        .mod (M::Velocity, pos (A), 0.4f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .filter (0, FT::LP24, 2500.0f, 0.25f, 0.0f, 0.5f)
        .env (0, 0.001f, 0.22f, 0.15f, 0.08f)
        .mono (0.02f, false)
        .dist (DistType::SoftClip, 0.2f, 0.5f)
        .macro (0, "FLICK").mod (M::Macro1, envP (1, EnvP::Decay), 0.1f)
        .macro (1, "TONE").mod (M::Macro2, pos (A), 0.5f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.4f)
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.4f)
        .tags ({ "house", "punchy", "short", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Riddim Square", "A sparse dubstep bass: a hard-clipped square whose filter is chopped open and shut in triplets, over a sine that holds the floor steady. Hard notes and the mod wheel open it. M1 chop, M2 grit, M3 resonance, M4 sub.")
        .wave (A, "Analog Square", 0.4f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.55f, true)
        .filter (0, FT::LP24, 300.0f, 0.35f, 0.3f, 0.3f)
        .lfo (0, LfoShape::square(), EighthT, LfoMode::Trigger).mod (M::Lfo1, cut (0), oct (3.0f), M::Macro1)
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .dist (DistType::HardClip, 0.5f, 0.8f)
        .env (0, 0.002f, 0.5f, 0.9f, 0.1f)
        .mono (0.03f)
        .macro (0, "CHOP", 0.7f)
        .macro (1, "GRIT").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "RES").mod (M::Macro3, reso (0), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.4f)
        .tags ({ "dubstep", "dark", "rhythmic", "aggressive", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bass", "Comb Growl", "A metallic growl: the neuro table through a comb filter tuned above the note, its tooth moving in eighths, over a clean sine. Hard notes growl more; the mod wheel lifts the comb and aftertouch makes it ring. M1 growl, M2 ring, M3 tone, M4 drive.")
        .wave (A, "Neuro", 0.3f).phase (A, 0.0f, 0.0f)
        .lfo (0, LfoShape::triangle(), Eighth, LfoMode::Trigger).mod (M::Lfo1, pos (A), 0.3f).mod (M::Lfo1, cut (0), oct (0.5f))
        .filter (0, FT::CombPlus, 784.0f, 0.85f, 0.0f, 1.0f)
        .filter (1, FT::LP24, 3000.0f, 0.1f)
        .sub (SubShape::Sine, 0, 0.55f, true)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .mod (M::Aftertouch, reso (0), 0.1f)
        .dist (DistType::Tube, 0.35f, 0.6f)
        .env (0, 0.002f, 0.5f, 0.9f, 0.1f)
        .mono (0.04f)
        .macro (0, "GROWL").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "RING").mod (M::Macro2, reso (0), 0.12f)
        .macro (2, "TONE").mod (M::Macro3, cut (1), oct (2.0f))
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.4f)
        .tags ({ "dnb", "dubstep", "metallic", "aggressive", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bass", "Index Growl", "A live FM growl: a sine modulated by another at the same pitch, the depth wobbling in eighths, over a clean sine floor. Hard notes and the mod wheel deepen the modulation; aftertouch drives it. M1 index, M2 wobble, M3 ratio, M4 drive.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.2f)
        .lfo (0, LfoShape::sine(), Eighth, LfoMode::Trigger).mod (M::Lfo1, xmodOf (A), 0.2f, M::Macro2)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::ModWheel, xmodOf (A), 0.3f)
        .mod (M::Aftertouch, pid::DistDrive, 0.3f)
        .filter (0, FT::LP24, 2500.0f, 0.2f, 0.0f, 0.4f)
        .sub (SubShape::Sine, 0, 0.5f, true)
        .dist (DistType::Tube, 0.4f, 0.7f)
        .env (0, 0.002f, 0.5f, 0.9f, 0.1f)
        .mono (0.03f)
        .macro (0, "INDEX").mod (M::Macro1, xmodOf (A), 0.3f)
        .macro (1, "WOBBLE", 0.7f)
        .macro (2, "RATIO").mod (M::Macro3, pitch (B), st (12.0f))
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.4f)
        .tags ({ "dubstep", "fm", "aggressive", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Plucks
    // =========================================================================================
    b.add ("Pluck", "Techno Blip", "A short techno blip: a square and a saw through a resonant ladder band-pass that snaps down on every note. Hard notes snap from higher; the mod wheel lets the notes ring longer. M1 centre, M2 resonance, M3 length, M4 echo.")
        .wave (A, "Square", 0.0f, 0.6f)
        .wave (B, "Saw", 0.0f, 0.4f).tune (B, 0, 0, 5.0f)
        .filter (0, FT::LadderBP12, 900.0f, 0.6f, 0.2f, 0.6f)
        .env (1, 0.0f, 0.08f, 0.0f, 0.05f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.12f, 0.0f, 0.08f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .delay (EighthD, 0.3f, 0.15f)
        .macro (0, "CENTRE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "RES").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "techno", "short", "plucky", "analog", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Shuffle Pluck", "A soft, round pluck from a gaussian pulse that is brighter for an instant at the front, with a swung echo for garage and house. Hard notes are brighter; the mod wheel rounds it off. M1 shape, M2 length, M3 echo, M4 space.")
        .wave (A, "Gauss Pulse", 0.3f)
        .env (1, 0.0f, 0.1f, 0.0f, 0.08f).mod (M::Env2, pos (A), 0.4f)
        .mod (M::Velocity, pos (A), 0.25f)
        .mod (M::ModWheel, pos (A), -0.25f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.001f, 0.3f, 0.0f, 0.2f)
        .delay (SixteenthD, 0.35f, 0.25f)
        .reverb (0.15f, 1.5f)
        .macro (0, "SHAPE").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "house", "soft", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Clipped Pluck", "A hard techno pluck: a square hard-clipped into a tick with a blip of pitch from above, thinned at the bottom. Hard notes clip and blip harder; the mod wheel lengthens it. M1 clip, M2 blip, M3 length, M4 tone.")
        .wave (A, "Analog Square", 0.3f)
        .env (1, 0.0f, 0.03f, 0.0f, 0.03f).mod (M::Env2, pitch (A), st (7.0f), M::Velocity)
        .filter (0, FT::HP12, 300.0f, 0.1f)
        .filter (1, FT::LP24, 5000.0f, 0.15f, 0.0f, 0.5f)
        .dist (DistType::HardClip, 0.6f, 0.8f)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .env (0, 0.001f, 0.15f, 0.0f, 0.08f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .reverb (0.12f, 1.0f, 0.4f)
        .macro (0, "CLIP").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "BLIP").mod (M::Macro2, envP (1, EnvP::Decay), 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "TONE").mod (M::Macro4, cut (1), -oct (1.5f))
        .tags ({ "techno", "aggressive", "punchy", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Metal Tick", "A tiny metallic tick from the ring metal table, very short, for minimal techno: harder notes ring more, the mod wheel lets it ring longer. M1 metal, M2 length, M3 thinner, M4 room.")
        .wave (A, "Ring Metal", 0.3f)
        .env (1, 0.0f, 0.05f, 0.0f, 0.04f).mod (M::Env2, pos (A), 0.3f)
        .mod (M::Velocity, pos (A), 0.25f)
        .filter (0, FT::HP12, 400.0f, 0.15f)
        .env (0, 0.0005f, 0.07f, 0.0f, 0.06f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .delay (Sixteenth, 0.25f, 0.15f).reverb (0.15f, 0.8f, 0.3f)
        .macro (0, "METAL").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.15f)
        .macro (2, "THIN").mod (M::Macro3, cut (0), oct (2.0f))
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "techno", "metallic", "short", "percussive", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Pads
    // =========================================================================================
    b.add ("Pad", "Warehouse Haze", "A dark techno pad: detuned saws and pink noise under a low-pass that drifts slowly by itself, in a long hall. The mod wheel and aftertouch open it; hard notes start a little brighter. M1 cutoff, M2 haze, M3 drift speed, M4 space.")
        .wave (A, "Analog Saw", 0.5f).unison (A, 4, 0.2f, 0.75f, 0.8f)
        .noise (NoiseType::Pink, 0.12f)
        .filter (0, FT::LP24, 700.0f, 0.25f, 0.0f, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.07f, LfoMode::Free).mod (M::Lfo1, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (2.0f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.5f))
        .env (0, 0.8f, 1.5f, 0.9f, 2.0f)
        .delay (QuarterD, 0.45f, 0.2f).reverb (0.45f, 6.0f, 0.9f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "HAZE").mod (M::Macro2, pid::NoiseLevel, 0.2f)
        .macro (2, "DRIFT").mod (M::Macro3, lfoRate (0), rateX2 * 2.0f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "techno", "dark", "noisy", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Afterhours Pad", "A deep house pad of a slowly moving pulse and a soft triangle an octave up, chorused. MPE: each finger's pressure opens its own note and sliding up the key widens its pulse. On an ordinary keyboard aftertouch and the mod wheel open it. M1 cutoff, M2 width, M3 chorus, M4 space.")
        .wave (A, "Square").warp (A, WarpMode::Pwm, 0.3f).unison (A, 2, 0.08f, 0.7f, 0.8f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 1)
        .lfoHz (0, LfoShape::triangle(), 0.3f, LfoMode::Free).mod (M::Lfo1, warpOf (A), 0.2f)
        .set (pid::MpeOn, 1.0f)
        .filter (0, FT::LP12, 1200.0f, 0.15f, 0.0f, 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .mod (M::Slide, warpOf (A), 0.3f)
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (0.6f))
        .env (0, 0.4f, 1.0f, 0.85f, 1.2f)
        .chorus (0.45f, 0.4f, 0.6f).reverb (0.35f, 4.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "WIDTH").mod (M::Macro2, warpOf (A), 0.3f)
        .macro (2, "CHORUS").mod (M::Macro3, pid::ChorusDepth, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "house", "warm", "soft", "warp", "unison", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity" });
}

} // namespace cnoidal::bank
