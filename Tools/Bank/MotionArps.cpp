// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Motion & Arps": arpeggios, step-sequenced patterns and pads that move in time. It
// is written to docs/preset-style-guide.md: every sound answers velocity and the mod wheel, eight
// answer aftertouch, and none promises a real instrument. Names say what the sound does, not a genre it belongs to: the
// verdicts on the earlier packs dropped genre stabs and chords far more often than anything else.
// It also plays parts of the engine no sound used yet: the Sample Hold, Donk and Clavinet tables
// (the last named for how it is built, not for what this sound is), and the step sequencer's Per
// Note mode, where each new arpeggio note gets the next step.
//
// The brief, one line per sound:
//   Arp       Rubber Steps (a round, hollow tone bouncing up, every third note an octave higher),
//             Clockwork (a tight, nasal tick in the order played, its notches moving every note),
//             Static Steps (a stepped, crushed sine in random order, every note a different
//             coarseness), Triplet Bloom (soft notes swelling in, rising and falling in
//             triplets), Climbing Light (small FM chimes climbing three octaves), Quarter Echoes
//             (a soft chord each beat, a dotted echo filling the gaps), Spiral Pluck (a pluck
//             running down and up, each note further round the stereo field), Whisper Run (more
//             air than tone, in random order), Low Walker (a round line walking an octave),
//             Grain Sparks (grains scattering out of each note as it falls), Crest Runner (a
//             cnoidal wave on a cycle of five shapes), Lazy Swing (a worn, round tone, heavily
//             swung), Skipping Octaves (a run skipping octaves in a pattern of seven), Backward
//             Steps (each note swells in and cuts off, like tape played backwards)
//   Sequence  Ratchet Pulse (eighths, every fourth one a quick ratchet), Talking Steps (a formant
//             filter speaking a phrase of six vowels), Scrubbed Pad (a pad's play position
//             jumping like a scrubbed tape), Loose Pulse (sixteenths that each play only by
//             chance), Swung Low (a swung bass line of short hits), Three Against Four (volume in
//             threes, filter in fours), Bell Pattern (soft FM strikes, loud and quiet, some an
//             octave up), Rolling Swell (the volume rolling smoothly through a pattern), Ghost
//             Notes (a groove of faint ghost notes and a few full hits)
//   Pad       Pulsing Haze (a soft pad pulsing in dotted eighths), Soft Gate Pad (a sixteenth gate
//             with rounded edges), Turning Pad (a phaser and the stereo field turning once a
//             bar), Swelling Bars (each bar swells up and falls back)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addMotionArps (Bank& b)
{
    b.pack ("Motion & Arps");

    // =========================================================================================
    // Arp: hold a chord
    // =========================================================================================
    b.add ("Arp", "Rubber Steps", "A bouncy, hollow house arp: hold a chord and a round tone skips up two octaves in sixteenths, every third note jumping an octave higher. Hard notes are brighter; the mod wheel adds the upper harmonics. Aftertouch opens the tone on held notes. M1 tone, M2 length, M3 echo, M4 space.")
        .wave (A, "Donk", 0.3f, 0.8f)
        .seq (0, { -1.0f, -1.0f, 1.0f }, Sixteenth, SeqMode::PerNote).modUni (M::Seq1, pitch (A), st (12.0f))
        .env (1, 0.001f, 0.12f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.5f)
        .filter (0, FT::LP12, 2500.0f, 0.2f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pos (A), 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.22f, 0.0f, 0.12f)
        .arp (ArpMode::Up, Sixteenth, 0.5f, 2)
        .delay (EighthD, 0.25f, 0.18f).reverb (0.15f, 1.5f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "house", "hollow", "plucky", "rhythmic", "punchy", "arp", "sequencer", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Arp", "Clockwork", "A tight, nasal, ticking arp for funk grooves: hold a few notes and they repeat in the order you played them, lightly swung, the tone shifting on every note in a cycle of five. Hard notes snap harder; the mod wheel hollows the tone. M1 notches, M2 snap, M3 echo, M4 room.")
        .wave (A, "Clavinet", 0.2f, 0.8f)
        .seq (0, { -1.0f, 0.2f, -0.4f, 0.8f, -0.7f }, Sixteenth, SeqMode::PerNote).modBi (M::Seq1, pos (A), 0.25f)
        .filter (0, FT::LP24, 3000.0f, 0.25f, 0.0f, 0.5f)
        .env (1, 0.001f, 0.08f, 0.0f, 0.08f).mod (M::Env2, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pos (A), 0.4f)
        .env (0, 0.001f, 0.25f, 0.15f, 0.08f)
        .arp (ArpMode::Played, Sixteenth, 0.5f, 1, 0.15f)
        .dist (DistType::Tape, 0.3f, 0.6f).delay (Eighth, 0.2f, 0.12f).reverb (0.12f, 1.2f)
        .macro (0, "NOTCHES").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "SNAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "percussive", "plucky", "short", "rhythmic", "arp", "sequencer", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Static Steps", "A glitchy, crushed digital arp: hold a chord and a stepped sine plays the notes at random in sixteenth triplets, each note somewhere from almost smooth to very coarse. Hard notes are coarser; the mod wheel lengthens the echoes. M1 steps, M2 tone, M3 echo, M4 space.")
        .wave (A, "Sample Hold", 0.3f, 0.8f)
        .modBi (M::Random, pos (A), 0.3f)
        .mod (M::Velocity, pos (A), 0.2f)
        .filter (0, FT::LP12, 6000.0f, 0.1f)
        .mod (M::ModWheel, pid::DelayFb, 0.3f)
        .env (0, 0.001f, 0.18f, 0.0f, 0.12f)
        .arp (ArpMode::Random, SixteenthT, 0.45f, 2)
        .delay (EighthD, 0.35f, 0.22f).reverb (0.2f, 2.0f)
        .macro (0, "STEPS").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), -oct (2.0f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "digital", "glitchy", "rhythmic", "experimental", "gritty", "arp", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Triplet Bloom", "A soft, dreamy, swelling arp: hold a chord and notes that bloom in rather than strike rise and fall over two octaves in eighth triplets while the filter slowly breathes. Hard notes are brighter; the mod wheel opens the filter. Aftertouch thickens the chorus. M1 tone, M2 swell, M3 echo, M4 space.")
        .wave (A, "Even Bloom", 0.3f, 0.6f).unison (A, 3, 0.1f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1)
        .filter (0, FT::LP24, 800.0f, 0.15f, 0.0f, 0.3f)
        .lfo (0, LfoShape::triangle(), Bars4, LfoMode::Free).modUni (M::Lfo1, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .mod (M::Aftertouch, pid::ChorusMix, 0.3f)
        .env (0, 0.08f, 0.5f, 0.6f, 0.6f)
        .arp (ArpMode::UpDown, EighthT, 0.9f, 2)
        .chorus (0.3f).delay (QuarterD, 0.35f, 0.2f).reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SWELL").mod (M::Macro2, envP (0, EnvP::Attack), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "dreamy", "soft", "lush", "evolving", "ambient", "arp", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Arp", "Climbing Light", "A bright, sparkling FM chime arp: hold a chord and small chimes climb three octaves in sixteenths and start again from the bottom, each echo thrown to the other side. Hard notes ring brighter; the mod wheel lengthens the echoes. M1 shine, M2 length, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.9f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .env (1, 0.001f, 0.15f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.4f)
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .mod (M::ModWheel, pid::DelayFb, 0.3f)
        .filter (0, FT::HP12, 300.0f, 0.05f)
        .env (0, 0.001f, 0.4f, 0.0f, 0.4f)
        .arp (ArpMode::Up, Sixteenth, 0.5f, 3)
        .delay (EighthD, 0.45f, 0.3f, DelayMode::PingPong).reverb (0.3f, 3.0f)
        .macro (0, "SHINE").mod (M::Macro1, xmodOf (A), 0.25f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "bright", "glassy", "wide", "rhythmic", "fm", "arp", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Quarter Echoes", "A soft, warm, rolling chord pulse: hold a chord and it sounds once a beat while a dotted-eighth echo bounces between the speakers to fill the gaps. Hard notes are brighter; the mod wheel brings the echo up. M1 tone, M2 length, M3 echo, M4 space.")
        .wave (A, "Hollow Saw", 0.3f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::LP12, 1600.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 0.001f, 0.3f, 0.2f, 0.3f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::DelayMix, 0.25f)
        .env (0, 0.002f, 0.6f, 0.2f, 0.3f)
        .arp (ArpMode::Chord, Quarter, 0.6f, 1)
        .delay (EighthD, 0.55f, 0.4f, DelayMode::PingPong).delayTone (200.0f, 4000.0f).reverb (0.25f, 2.5f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "warm", "soft", "rhythmic", "downtempo", "wide", "arp", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Spiral Pluck", "A wide, spiralling pluck arp: hold a chord and a bright pluck that darkens as it dies runs down and back up two octaves in sixteenths, each note panned further round the stereo field. Hard notes are brighter; the mod wheel lets the notes ring longer. M1 tone, M2 spread, M3 echo, M4 space.")
        .wave (A, "Pluck Decay", 0.0f, 0.8f)
        .env (1, 0.001f, 0.3f, 0.0f, 0.2f).mod (M::Env2, pos (A), 0.8f)
        .seq (0, { -1.0f, -0.5f, 0.0f, 0.5f, 1.0f, 0.5f, 0.0f, -0.5f }, Sixteenth, SeqMode::PerNote).modBi (M::Seq1, pid::VoicePan, 0.9f, M::Macro2)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .env (0, 0.001f, 0.35f, 0.0f, 0.25f)
        .arp (ArpMode::DownUp, Sixteenth, 0.6f, 2)
        .delay (Eighth, 0.3f, 0.18f).reverb (0.25f, 2.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SPREAD", 0.75f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "plucky", "wide", "rhythmic", "arp", "sequencer", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Whisper Run", "A breathy, airy whisper arp, more air than tone: hold a chord and the notes run in random order in sixteenth triplets through a narrow band that follows the key. Hard notes open the band; the mod wheel brings out the tone under the breath. M1 band, M2 breath, M3 echo, M4 space.")
        .wave (A, "Saw", 0.0f, 0.6f)
        .noise (NoiseType::Pink, 0.5f, 0.0f)                            // M2 BREATH, saved at full, brings it to 1
        .filter (0, FT::BP12, 1500.0f, 0.25f, 0.0f, 1.0f)
        .env (1, 0.001f, 0.15f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, level (A), 0.4f)
        .env (0, 0.005f, 0.25f, 0.4f, 0.15f)
        .arp (ArpMode::Random, SixteenthT, 0.6f, 2)
        .delay (Eighth, 0.4f, 0.25f).reverb (0.35f, 3.0f)
        .macro (0, "BAND").mod (M::Macro1, reso (0), 0.3f)
        .macro (1, "BREATH", 1.0f).mod (M::Macro2, pid::NoiseLevel, 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "airy", "noisy", "soft", "ambient", "arp", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Low Walker", "A deep, round walking bass arp: hold a chord and its notes walk up and back down an octave below in short eighths, a little darker on each step. Hard notes are brighter; the mod wheel adds drive. M1 tone, M2 length, M3 drive, M4 room.")
        .wave (A, "Triangle", 0.0f, 0.8f).tune (A, -1)
        .sub (SubShape::Sine, -1, 0.4f)
        .filter (0, FT::LP24, 600.0f, 0.2f, 0.2f, 0.3f)
        .seq (0, { 1.0f, 0.5f, 0.0f, -0.5f }, Eighth, SeqMode::PerNote).modBi (M::Seq1, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::DistDrive, 0.4f)
        .env (0, 0.002f, 0.25f, 0.3f, 0.1f)
        .arp (ArpMode::UpDown, Eighth, 0.7f, 1)
        .dist (DistType::Tube, 0.2f, 0.5f).reverb (0.1f, 1.0f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.25f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "deep", "warm", "sub", "rhythmic", "hip-hop", "short", "dry", "arp", "sequencer", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Grain Sparks", "A sparkling, fizzy granular arpeggio: hold a chord and the notes fall through three octaves in eighths, each throwing off a scatter of shimmering grains into the echo. Hard notes throw more grains; the mod wheel scatters them wider. M1 sparks, M2 length, M3 echo, M4 space.")
        .grain (A, "Shimmer", 0.3f, 0.08f, 80.0f, 1.0f).cloud (A, 0.4f, 0.1f, 0.2f, 0.9f)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, 1)
        .mod (M::Velocity, oscParam (A, OscP::GrnDensity), 0.3f)
        .mod (M::ModWheel, oscParam (A, OscP::GrnSpray), 0.4f)
        .filter (0, FT::HP12, 400.0f, 0.05f)
        .env (0, 0.001f, 0.4f, 0.3f, 0.3f)
        .arp (ArpMode::Down, Eighth, 0.7f, 3)
        .delay (SixteenthD, 0.45f, 0.3f).reverb (0.4f, 4.0f, 0.8f)
        .macro (0, "SPARKS").mod (M::Macro1, level (B), -0.5f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "glassy", "airy", "bright", "ambient", "granular", "arp", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Crest Runner", "A warm, ever-changing cnoidal arp: hold a chord and it runs up and back down two octaves in sixteenths, each note a sharper or softer crest, so the run never quite repeats. Hard notes are brighter; the mod wheel sharpens the crests. Aftertouch brightens held notes. M1 crests, M2 tone, M3 echo, M4 space.")
        .wave (A, "Cnoidal", 0.2f, 0.8f)
        .seq (0, { -1.0f, -0.4f, 0.2f, 0.8f, 0.1f }, Sixteenth, SeqMode::PerNote).modBi (M::Seq1, pos (A), 0.35f)
        .filter (0, FT::LP12, 3500.0f, 0.15f, 0.0f, 0.4f)
        .env (1, 0.001f, 0.2f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pos (A), 0.3f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.001f, 0.3f, 0.2f, 0.2f)
        .arp (ArpMode::UpDown, Sixteenth, 0.55f, 2)
        .delay (EighthD, 0.35f, 0.2f).reverb (0.2f, 2.0f)
        .macro (0, "CRESTS").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "rhythmic", "evolving", "warm", "cnoidal", "arp", "sequencer", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Arp", "Lazy Swing", "A laid-back, heavily swung lo-fi arp on a round, worn tone that wobbles like an old tape: hold a few notes and they repeat in the order you played them. Hard notes are brighter; the mod wheel adds saturation. M1 wobble, M2 tone, M3 drive, M4 room.")
        .wave (A, "FM 2-1", 0.25f, 0.7f)
        .wave (B, "Triangle", 0.0f, 0.4f)
        .lfoHz (0, LfoShape::sine(), 0.6f, LfoMode::Free).mod (M::Lfo1, fine (A), ct (8.0f)).mod (M::Lfo1, fine (B), ct (8.0f))
        .filter (0, FT::LP12, 2600.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::DistDrive, 0.4f)
        .env (0, 0.002f, 0.35f, 0.2f, 0.2f)
        .arp (ArpMode::Played, Eighth, 0.6f, 1, 0.35f)
        .dist (DistType::Tape, 0.25f, 0.6f).reverb (0.2f, 1.8f)
        .macro (0, "WOBBLE").mod (M::Macro1, lfoRate (0), rateX2)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "lo-fi", "hip-hop", "warm", "vintage", "soft", "rhythmic", "arp", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Skipping Octaves", "A bright, skipping digital arp: hold a chord and its notes run up in sixteenths, some jumping an octave in an uneven pattern of seven, so every bar skips differently. Hard notes are brighter; the mod wheel fills out the tone. M1 tone, M2 length, M3 echo, M4 space.")
        .wave (A, "Square Build", 0.4f, 1.0f)
        .seq (0, { -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f }, Sixteenth, SeqMode::PerNote).modUni (M::Seq1, pitch (A), st (12.0f))
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, pos (A), 0.4f)
        .env (0, 0.001f, 0.2f, 0.4f, 0.08f)
        .arp (ArpMode::Up, Sixteenth, 0.55f, 1)
        .delay (EighthT, 0.3f, 0.15f).reverb (0.15f, 1.5f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), -oct (2.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "digital", "bright", "rhythmic", "electro", "arp", "sequencer", "wavetable", "velocity", "mod-wheel" });

    b.add ("Arp", "Backward Steps", "A soft, dreamy, reversed-sounding arpeggio: hold a chord and its notes rise and fall in eighths, each swelling in from nothing and stopping dead like a tape played backwards. Hard notes are brighter; the mod wheel makes the swells longer. M1 tone, M2 swell, M3 echo, M4 space.")
        .wave (A, "Spectral Tilt", 0.4f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.5f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Attack), 0.02f)               // a little longer: the steps are short
        .env (0, 0.02f, 0.1f, 1.0f, 0.02f).envShape (0, 0.6f, 0.0f, 0.0f)
        .arp (ArpMode::UpDown, Eighth, 0.95f, 2)
        .delay (Quarter, 0.3f, 0.2f).reverb (0.4f, 3.0f, 0.8f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SWELL", 1.0f).mod (M::Macro2, envP (0, EnvP::Attack), 0.1384f)   // 0.02 s to 0.2 s on the attack's curve; saved at full
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "dreamy", "soft", "eerie", "ambient", "arp", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Sequence: hold a chord, the step sequencers make the rhythm
    // =========================================================================================
    b.add ("Sequence", "Ratchet Pulse", "A punchy, resonant ratchet sequence: hold a chord and it plays in short eighths, every fourth breaking into a quick ratchet of four hits with the filter snapping open. Hard notes open it more; the mod wheel adds resonance. M1 cutoff, M2 snap, M3 echo, M4 space.")
        .wave (A, "Analog Saw", 0.0f, 0.6f).unison (A, 3, 0.15f)
        .wave (B, "Analog Square", 0.0f, 0.4f).tune (B, -1)
        .filter (0, FT::LP24, 500.0f, 0.35f, 0.2f, 0.3f)
        .seq (0, { 1, 1, -1, -1, -1, -1, -1, -1,   1, 1, -1, -1, -1, -1, -1, -1,
                   1, 1, -1, -1, -1, -1, -1, -1,   1, -1, 1, -1, 1, -1, 1, -1 }, SixtyFourth, SeqMode::Free)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .modUni (M::Seq1, cut (0), oct (2.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .env (0, 0.005f, 1.0f, 1.0f, 0.2f)
        .delay (EighthD, 0.3f, 0.15f).reverb (0.18f, 1.8f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SNAP").mod (M::Macro2, reso (0), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "electro", "rhythmic", "punchy", "techno", "analog", "sequencer", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Sequence", "Talking Steps", "A chord that talks in rhythm: hold it and a vowel filter steps to a new vowel every eighth in a phrase of six, so it seems to speak a shifting sentence. Hard notes speak louder and brighter; the mod wheel makes the vowels more pronounced. Aftertouch brightens the voice. M1 vowels, M2 tone, M3 glide, M4 space.")
        .wave (A, "Analog Saw", 0.0f, 0.7f).unison (A, 2, 0.08f)
        .wave (B, "Pulse Width", 0.3f, 0.4f)
        .filter (0, FT::Formant, 1000.0f, 0.5f, 0.0f, 0.0f).morph (0, 0.4f)
        .seq (0, { -1.0f, 0.6f, -0.3f, 1.0f, 0.2f, -0.7f }, Eighth, SeqMode::Free).seqSlidesAll (0).modBi (M::Seq1, morphOf (0), 0.4f)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .env (0, 0.02f, 1.0f, 1.0f, 0.4f)
        .delay (QuarterD, 0.3f, 0.15f).reverb (0.25f, 2.2f)
        .macro (0, "VOWELS").mod (M::Macro1, morphOf (0), 0.3f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.0f))
        .macro (2, "GLIDE").mod (M::Macro3, seqParam (0, SeqP::Glide), 0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "experimental", "rhythmic", "hollow", "evolving", "sequencer", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Sequence", "Scrubbed Pad", "A warm granular pad scrubbed like tape: hold a chord and its play position jumps to eight different moments every bar, back and forth under the chord. Hard notes are brighter; the mod wheel blurs the jumps. M1 grain, M2 blur, M3 tone, M4 space.")
        .grain (A, "Warm Pad", 0.3f, 0.12f, 20.0f, 0.9f).cloud (A, 0.1f, 0.0f, 0.0f, 0.8f)
        .seq (0, { -0.8f, 0.4f, -0.2f, 0.9f, -0.5f, 0.1f, 0.7f, -0.9f }, Eighth, SeqMode::Free).modBi (M::Seq1, pos (A), 0.3f)
        .filter (0, FT::LP12, 3000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, oscParam (A, OscP::GrnSpray), 0.4f)
        .env (0, 0.1f, 1.0f, 1.0f, 1.0f)
        .reverb (0.35f, 3.5f, 0.8f)
        .macro (0, "GRAIN").mod (M::Macro1, oscParam (A, OscP::GrnSize), -0.3f)
        .macro (1, "BLUR").mod (M::Macro2, oscParam (A, OscP::GrnSpray), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "evolving", "warm", "rhythmic", "lo-fi", "experimental", "granular", "sequencer", "velocity", "mod-wheel" });

    b.add ("Sequence", "Loose Pulse", "A soft, ever-changing pulse: hold a chord and it plays in sixteenths, each hit only by chance, so the rhythm shifts every bar while the main beats stay put. Hard notes are brighter; the mod wheel thickens the tone. M1 tone, M2 length, M3 echo, M4 space.")
        .wave (A, "Pulse Width", 0.3f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, 1)
        .seq (0, { 1, -1, 1, -1, 1, -1, 1, -1,   1, -1, 1, -1, 1, -1, 1, -1,
                   1, -1, 1, -1, 1, -1, 1, -1,   1, -1, 1, -1, 1, -1, 1, -1 }, ThirtySecond, SeqMode::Free).seqSlidesAll (0)
        .seqChance (0, { 1.0f, 1.0f, 0.35f, 1.0f, 0.6f, 1.0f, 0.3f, 1.0f,   1.0f, 1.0f, 0.5f, 1.0f, 0.75f, 1.0f, 0.25f, 1.0f,
                         1.0f, 1.0f, 0.4f, 1.0f, 0.65f, 1.0f, 0.3f, 1.0f,   1.0f, 1.0f, 0.45f, 1.0f, 0.8f, 1.0f, 0.5f, 1.0f })
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .filter (0, FT::LP12, 2500.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pos (A), 0.4f)
        .env (0, 0.005f, 1.0f, 1.0f, 0.2f)
        .delay (EighthD, 0.35f, 0.2f).reverb (0.25f, 2.5f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "LENGTH").mod (M::Macro2, seqParam (0, SeqP::Glide), 0.4f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "rhythmic", "evolving", "soft", "downtempo", "sequencer", "wavetable", "velocity", "mod-wheel" });

    b.add ("Sequence", "Swung Low", "A swung, laid-back hip-hop bass line: hold one low note and it plays short, round hits and rests that lean back into the groove. Hard notes open it more; the mod wheel adds drive. M1 cutoff, M2 swing, M3 drive, M4 room.")
        .wave (A, "Tube Bass", 0.3f, 0.8f).tune (A, -1)
        .sub (SubShape::Sine, -1, 0.4f)
        .filter (0, FT::LadderLP24, 400.0f, 0.3f, 0.2f, 0.3f)
        .seq (0, { 1, -1, -1, 1,  -1, 1, -1, -1,  1, -1, 1, -1,  -1, -1, 1, -1 }, Sixteenth, SeqMode::Trigger).seqSwing (0, 0.4f)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .seq (1, { -1.0f, 1.0f }, Eighth, SeqMode::Trigger).modUni (M::Seq2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::DistDrive, 0.4f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f)
        .dist (DistType::Tube, 0.2f, 0.5f).reverb (0.08f, 1.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "SWING").mod (M::Macro2, seqParam (0, SeqP::Swing), 0.3f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "hip-hop", "deep", "rhythmic", "warm", "short", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Three Against Four", "A hollow, polyrhythmic pulse: hold a chord and its volume pulses every three sixteenths while the filter sweeps every four, lining up only once every three beats. Hard notes are brighter; the mod wheel gives the sweep a resonant edge. M1 cutoff, M2 resonance, M3 echo, M4 space.")
        .wave (A, "Gauss Pulse", 0.5f, 0.7f).unison (A, 2, 0.1f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 1)
        .filter (0, FT::LP24, 1800.0f, 0.25f, 0.1f, 0.3f)
        .seq (0, { 1.0f, 0.2f, -1.0f }, Sixteenth, SeqMode::Free)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .seq (1, { 1.0f, -0.3f, -0.6f, -1.0f }, Sixteenth, SeqMode::Free).modBi (M::Seq2, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .modBi (M::Seq2, reso (0), 0.15f, M::ModWheel)
        .env (0, 0.005f, 1.0f, 1.0f, 0.2f)
        .delay (QuarterT, 0.3f, 0.15f).reverb (0.2f, 2.0f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "electro", "rhythmic", "hollow", "experimental", "unison", "sequencer", "wavetable", "velocity", "mod-wheel" });

    b.add ("Sequence", "Bell Pattern", "A glassy, rhythmic FM bell pattern: hold a chord and soft strikes play in sixteenths, with accents in a cycle of eight and octave lifts in a cycle of ten that drift apart. Hard notes strike brighter; the mod wheel adds more clang. M1 shine, M2 tone, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.9f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 9, 69.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.15f)
        .seq (0, { 0.7f, -0.3f, 0.3f, -0.6f, 0.6f, -0.5f, 0.1f, -0.4f }, Sixteenth, SeqMode::Trigger)
        .lfo (0, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f, M::Seq1)
        .seq (1, { -1, -1, 1, -1, -1, -1, 1, -1, -1, 1 }, Sixteenth, SeqMode::Trigger)
        .modUni (M::Seq2, pitch (A), st (12.0f)).modUni (M::Seq2, pitch (B), st (12.0f))
        .filter (0, FT::LP12, 8000.0f, 0.1f, 0.0f, 0.3f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::ModWheel, xmodOf (A), 0.25f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.5f)
        .dist (DistType::Tape, 0.25f, 0.5f).delay (EighthD, 0.4f, 0.25f).reverb (0.3f, 3.0f)
        .macro (0, "SHINE").mod (M::Macro1, xmodOf (A), 0.2f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), -oct (2.0f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "glassy", "bright", "rhythmic", "pop", "fm", "sequencer", "wavetable", "velocity", "mod-wheel" });

    b.add ("Sequence", "Rolling Swell", "A soft chord that breathes in a slow, uneven rhythm: hold it and its volume glides up and down through a pattern of eight eighths. Hard notes are brighter; the mod wheel makes the brightness roll with it. M1 floor, M2 tone, M3 edges, M4 space.")
        .wave (A, "Harmonic Sweep", 0.4f, 0.6f).unison (A, 3, 0.1f)
        .wave (B, "Triangle", 0.0f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 1400.0f, 0.1f, 0.0f, 0.3f)
        .seq (0, { 1.0f, 0.2f, 0.7f, -0.4f, 0.9f, -0.8f, 0.5f, -0.1f }, Eighth, SeqMode::Free)
        .seqSlides (0, { 1, 2, 3, 4, 5, 6, 7, 8 }, 1.0f)
        .amp (0.4f).modBi (M::Seq1, pid::AmpLevel, 0.4f)
        .modBi (M::Seq1, cut (0), oct (0.8f), M::ModWheel)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.3f, 1.0f, 1.0f, 1.5f)
        .chorus (0.3f).reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "FLOOR").mod (M::Macro1, pid::AmpLevel, 0.3f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "EDGES").mod (M::Macro3, seqParam (0, SeqP::Glide), -0.5f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "soft", "evolving", "rhythmic", "dreamy", "sequencer", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Sequence", "Ghost Notes", "A loose, human, funky groove of faint ghost notes: hold a chord and a full hit falls on a different step of each beat. Hard notes are brighter; the mod wheel opens the tone. M1 length, M2 tone, M3 echo, M4 room.")
        .wave (A, "Pluck Decay", 0.4f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1)
        .seq (0, {  1, -1, -0.6f, -1, -0.6f, -1, -0.6f, -1,   -0.6f, -1, 1, -1, -0.6f, -1, -0.6f, -1,
                   -0.6f, -1, -0.6f, -1, 1, -1, -0.6f, -1,   -0.6f, -1, -0.6f, -1, -0.6f, -1, 1, -1 }, ThirtySecond, SeqMode::Free).seqSlidesAll (0)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .modUni (M::Seq1, cut (0), oct (1.5f))
        .filter (0, FT::LP12, 900.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .env (0, 0.005f, 1.0f, 1.0f, 0.2f)
        .delay (Sixteenth, 0.2f, 0.12f).reverb (0.15f, 1.4f)
        .macro (0, "LENGTH").mod (M::Macro1, seqParam (0, SeqP::Glide), 0.4f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "rhythmic", "percussive", "warm", "hip-hop", "soft", "sequencer", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Pad: pads that move in time
    // =========================================================================================
    b.add ("Pad", "Pulsing Haze", "A soft, warm, wide pad that pulses gently in dotted eighths against the beat, its filter slowly opening as the chord is held, for ambient and downtempo. Hard notes are brighter; the mod wheel opens the filter. Aftertouch spreads the voices wider. M1 pulse, M2 tone, M3 width, M4 space.")
        .wave (A, "Spectral Tilt", 0.3f, 0.6f).unison (A, 4, 0.12f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1)
        .filter (0, FT::LP24, 1500.0f, 0.1f, 0.0f, 0.3f)
        .env (1, 2.0f, 2.0f, 1.0f, 2.0f).mod (M::Env2, cut (0), oct (1.0f))
        .lfo (0, LfoShape::sine(), EighthD, LfoMode::Free)
        .amp (0.75f).modBi (M::Lfo1, pid::AmpLevel, 0.25f, M::Macro1)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .mod (M::Aftertouch, detuneOf (A), 0.2f)
        .env (0, 0.8f, 1.0f, 1.0f, 2.0f)
        .chorus (0.3f).reverb (0.4f, 4.0f, 0.8f)
        .macro (0, "PULSE", 1.0f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "WIDTH").mod (M::Macro3, detuneOf (A), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "soft", "lush", "rhythmic", "ambient", "warm", "wide", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Soft Gate Pad", "A warm, lush, softly gated pad in sixteenths, each step gliding into the next so the chord pulses rather than cuts, for trance and house. Hard notes are brighter; the mod wheel rounds the edges further. Aftertouch opens the filter. M1 fill, M2 tone, M3 glide, M4 space.")
        .sample (A, "Warm Pad", 0.7f)
        .wave (B, "Saw", 0.0f, 0.3f).unison (B, 3, 0.15f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.3f)
        .seq (0, { 1, -1, 1, 1,  -1, 1, -1, 1,  1, -1, 1, 1,  -1, 1, 1, -1 }, Sixteenth, SeqMode::Free)
        .seqSlides (0, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 }, 0.35f)
        .amp (0.15f).modUni (M::Seq1, pid::AmpLevel, 0.85f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, seqParam (0, SeqP::Glide), 0.4f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .env (0, 0.2f, 1.0f, 1.0f, 1.2f)
        .reverb (0.35f, 3.0f, 0.8f)
        .macro (0, "FILL").mod (M::Macro1, pid::AmpLevel, 0.3f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "GLIDE").mod (M::Macro3, seqParam (0, SeqP::Glide), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "trance", "lush", "rhythmic", "warm", "sequencer", "sample", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Turning Pad", "A hollow, wide, evolving pad that turns slowly: a phaser sweeps through it while the sound circles between the speakers once a bar, for ambient beds. Hard notes are brighter; the mod wheel deepens the phaser. Aftertouch brings the phaser forward. M1 sweep, M2 tone, M3 circle, M4 space.")
        .wave (A, "Odd Bloom", 0.4f, 0.6f).unison (A, 3, 0.1f)
        .wave (B, "Triangle", 0.0f, 0.4f)
        .filter (0, FT::LP24, 2200.0f, 0.1f, 0.0f, 0.3f)
        .lfo (0, LfoShape::sine(), Bar1, LfoMode::Free).modBi (M::Lfo1, pid::VoicePan, 0.5f)
        .phaser (0.5f, 0.3f, 0.6f, 700.0f, 0.5f, 0.6f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::PhaserDepth, 0.3f)
        .mod (M::Aftertouch, pid::PhaserMix, 0.3f)
        .env (0, 0.6f, 1.0f, 1.0f, 2.0f)
        .reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "SWEEP").mod (M::Macro1, pid::PhaserFb, 0.3f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "CIRCLE").mod (M::Macro3, lfoRate (0), rateX2)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "hollow", "wide", "evolving", "ambient", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pad", "Swelling Bars", "A warm, lush pad that swells up through each bar and falls back at the next, restarting with every chord so changes bloom from the low point. Hard notes are brighter; the mod wheel opens the filter at the top of each swell. Aftertouch opens the filter. M1 depth, M2 tone, M3 length, M4 space.")
        .wave (A, "Even Bloom", 0.5f, 0.6f).unison (A, 3, 0.1f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, -1)
        .filter (0, FT::LP24, 1200.0f, 0.1f, 0.0f, 0.3f)
        .lfo (0, LfoShape::attackSwell(), Bar1, LfoMode::Trigger)
        .amp (0.3f).modUni (M::Lfo1, pid::AmpLevel, 0.7f)
        .modUni (M::Lfo1, cut (0), oct (1.5f), M::ModWheel)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.3f, 1.0f, 1.0f, 2.0f)
        .chorus (0.25f).reverb (0.4f, 4.5f, 0.85f)
        .macro (0, "DEPTH").mod (M::Macro1, pid::AmpLevel, -0.2f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "LENGTH").mod (M::Macro3, lfoRate (0), -0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "warm", "lush", "evolving", "rhythmic", "unison", "wavetable", "velocity", "mod-wheel", "aftertouch" });
}

} // namespace cnoidal::bank
