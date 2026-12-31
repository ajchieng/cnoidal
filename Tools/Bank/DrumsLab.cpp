// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Drums & Lab": one drum per preset on the sampled kit, leaning toward hip-hop
// (trap, drill and boom-bap), and three drum patterns from the step sequencer. It is written to
// docs/preset-style-guide.md: every sound answers velocity, none promises a real instrument beyond
// the drum it is built on, and no sound is called an "808" (a deny-listed model name): the long,
// tuned sub kick is named for what it does. It also plays the last samples no sound used: Kick, Rim
// and Cowbell. The user accepted this pack without listening (2026-12-30), so nothing here has
// passed by ear yet.
//
// The brief, one line per sound:
//   Drums     Tuned Sub Kick (a kick's click over a long sub tuned by the key), Hard Kick (the kick
//             clipped hard), Dusty Kick (the kick muffled and crunched), Rim Click (the rim, dry),
//             Rim Room (the rim in a small room), Tuned Cowbell (the cowbell played as a melody,
//             darkened), Snap (a clap cut short and thin), Lo-Fi Snare (the snare crunched and
//             muffled), Reverse Snare (the snare backwards, swelling into the beat), Deep Tom (the low
//             tom tuned by the key), Bright Tom (the high tom tuned by the key), Dusty Hat (the open
//             hat tuned down and crunched), Wide Clap (the clap spread wide in a short room)
//   Sequence  Hat Roll (sixteenth hats with rolls of thirty-seconds), Rim Pattern (a syncopated
//             rim figure), Shuffle Groove (a swung groove of noise bursts)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // One hit that falls away fast: 1 down to 0 across one LFO cycle, steeper as `curve` rises.
    LfoShape tick (float curve)
    {
        LfoShape s;
        s.add (0.0f, 1.0f, -curve);
        s.add (1.0f, 0.0f);
        return s;
    }
}

void addDrumsLab (Bank& b)
{
    b.pack ("Drums & Lab");

    // =========================================================================================
    // Drums: four hits from soft to hard on the audition page
    // =========================================================================================
    b.add ("Drums", "Tuned Sub Kick", "A deep, punchy tuned sub kick: a kick click over a long sine sub that follows the key, with a pitch drop, for trap and drill bass lines. Hard hits punch harder; the mod wheel lengthens the tail. M1 tail, M2 click, M3 drive, M4 punch.")
        .sample (A, "Kick", 0.6f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.9f).tune (B, -1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (B), st (12.0f))
        .mod (M::Velocity, level (A), 0.3f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .env (0, 0.0005f, 1.6f, 0.0f, 0.3f).envShape (0, 0.0f, -0.25f, -0.45f)
        .mono (0.0f, false).velocity (0.4f)
        .dist (DistType::Tube, 0.2f, 0.5f)
        .macro (0, "TAIL").mod (M::Macro1, envP (0, EnvP::Decay), 0.3f)
        .macro (1, "CLICK").mod (M::Macro2, level (A), 0.3f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "PUNCH").mod (M::Macro4, envP (1, EnvP::Decay), 0.2f)
        .tags ({ "hip-hop", "trap", "drill", "deep", "punchy", "sub", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Hard Kick", "A hard, punchy, aggressive kick clipped short and loud, its click sharpened again after the clipping, for drill, hard trap and aggressive hip-hop. Every key plays the same drum. Hard hits are driven harder. M1 drive, M2 length, M3 tone, M4 room.")
        .sample (A, "Kick", 1.0f).fixedPitch (A)
        .env (0, 0.0005f, 0.4f, 0.0f, 0.1f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::HardClip, 0.3f, 1.0f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .transient (0.6f, -0.2f, 0.4f)
        .filter (0, FT::LP12, 9000.0f, 0.05f)
        .macro (0, "DRIVE").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f).mod (M::Macro2, pid::TransSustain, 0.25f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (2.0f))
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .reverb (0.0f, 0.8f, 0.3f)
        .tags ({ "punchy", "aggressive", "hip-hop", "trap", "drill", "short", "dry", "sample", "velocity", "mono" });

    b.add ("Drums", "Dusty Kick", "A dusty, warm kick muffled and crunched by a low sample rate and tape, as if lifted from an old record, for boom bap and lo-fi hip-hop. Every key plays the same drum. Hard hits are louder and brighter. M1 dust, M2 tone, M3 length, M4 room.")
        .sample (A, "Kick", 1.0f).fixedPitch (A)
        .filter (0, FT::LP12, 2500.0f, 0.1f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.0005f, 0.5f, 0.0f, 0.15f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::Downsample, 0.3f, 0.5f)
        .reverb (0.08f, 0.8f, 0.3f)
        .macro (0, "DUST").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "lo-fi", "hip-hop", "vintage", "warm", "dry", "sample", "velocity", "mono" });

    b.add ("Drums", "Rim Click", "A dry, tight, clean rim shot sample, a little thinned at the bottom, for crisp hip-hop, R&B and drill rim patterns. Every key plays the same drum. Hard hits are brighter. M1 tone, M2 length, M3 body, M4 room.")
        .sample (A, "Rim", 1.0f).fixedPitch (A)
        .filter (0, FT::HP12, 300.0f, 0.05f)
        .filter (1, FT::LP12, 6000.0f, 0.05f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .env (0, 0.0005f, 0.2f, 0.0f, 0.08f)
        .mono (0.0f, false).velocity (0.6f)
        .reverb (0.0f, 0.6f, 0.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "BODY").mod (M::Macro3, cut (0), -oct (1.5f))
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "drill", "r&b", "percussive", "short", "clean", "dry", "sample", "velocity", "mono" });

    b.add ("Drums", "Rim Room", "A rim shot in a small, bright room, a little lower and longer, for the sparse rim patterns of drill and dark trap. Every key plays the same drum. Hard hits are brighter; the mod wheel makes the room bigger. M1 tone, M2 room, M3 length, M4 pitch.")
        .sample (A, "Rim", 1.0f).fixedPitch (A).tune (A, 0, -2)
        .filter (0, FT::LP12, 5000.0f, 0.05f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::ReverbSize, 0.3f)
        .env (0, 0.0005f, 0.35f, 0.0f, 0.2f)
        .mono (0.0f, false).velocity (0.6f)
        .reverb (0.3f, 0.9f, 0.4f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbMix, 0.25f).mod (M::Macro2, pid::ReverbDecay, 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "PITCH").mod (M::Macro4, pitch (A), st (5.0f))
        .tags ({ "percussive", "hip-hop", "trap", "drill", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Tuned Cowbell", "A dark, metallic tuned cowbell that follows the key you play, with a short echo, to carry a melody in dark trap and phonk. Hard hits are brighter; the mod wheel lets it ring longer. M1 tone, M2 length, M3 echo, M4 room.")
        .sample (A, "Cowbell", 1.0f)
        .filter (0, FT::LP12, 2500.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .env (0, 0.0005f, 0.5f, 0.0f, 0.3f)
        .mono (0.0f, false).velocity (0.6f)
        .delay (EighthD, 0.25f, 0.15f).reverb (0.12f, 1.2f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "hip-hop", "trap", "metallic", "dark", "percussive", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Snap", "A short, bright snap: the sampled clap cut very short and thinned so it lands like a finger snap, for R&B, pop and trap. Every key plays the same drum. Hard hits are brighter. M1 tone, M2 length, M3 body, M4 room.")
        .sample (A, "Clap", 1.0f).fixedPitch (A).tune (A, 0, 3)
        .filter (0, FT::HP12, 600.0f, 0.1f)
        .filter (1, FT::LP12, 7000.0f, 0.05f).gain (1, 9.0f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .env (0, 0.0005f, 0.16f, 0.0f, 0.06f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::SoftClip, 0.3f, 1.0f)
        .reverb (0.12f, 0.6f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "BODY").mod (M::Macro3, cut (0), -oct (1.5f))
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "percussive", "short", "bright", "hip-hop", "trap", "r&b", "sample", "velocity", "mono" });

    b.add ("Drums", "Lo-Fi Snare", "A dusty, crunchy snare crushed by a low sample rate, muffled and saturated, for boom bap and lo-fi hip-hop beats. Every key plays the same drum. Hard hits are brighter. M1 crunch, M2 tone, M3 length, M4 room.")
        .sample (A, "Snare", 1.0f).fixedPitch (A)
        .filter (0, FT::LP12, 3500.0f, 0.1f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .env (0, 0.0005f, 0.35f, 0.0f, 0.15f)
        .mono (0.0f, false).velocity (0.6f)
        .lofi (9000.0f, 9.0f, 0.15f, 0.0f, 0.55f, 0.7f)
        .reverb (0.12f, 0.8f, 0.3f)
        .macro (0, "CRUNCH").mod (M::Macro1, pid::LofiRate, -0.25f).mod (M::Macro1, pid::LofiBits, -0.25f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.5f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "lo-fi", "hip-hop", "vintage", "gritty", "sample", "velocity", "mono" });

    b.add ("Drums", "Reverse Snare", "A reverse snare: the sampled snare played backwards into a room, swelling up and stopping dead on the beat, a lead-in for drops and transitions. Every key plays the same drum. Hard hits are louder and brighter; the mod wheel adds more room. M1 tone, M2 room, M3 length, M4 pitch.")
        .sample (A, "Snare", 1.0f, 0.55f).fixedPitch (A).o (A, OscP::SmpReverse, 1.0f)
        .filter (0, FT::LP12, 6000.0f, 0.05f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, pid::ReverbMix, 0.25f)
        .env (0, 0.0005f, 2.0f, 1.0f, 0.5f)
        .mono (0.0f, false).velocity (0.6f)
        .reverb (0.3f, 1.5f, 0.5f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbSize, 0.3f).mod (M::Macro2, pid::ReverbDecay, 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "PITCH").mod (M::Macro4, pitch (A), st (5.0f))
        .tags ({ "hip-hop", "experimental", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Deep Tom", "A deep, boomy low tom that follows the key you play, with a short room, so a run of notes makes a fill, for hip-hop and trap. Hard hits are brighter; the mod wheel lengthens them. M1 tone, M2 length, M3 drop, M4 room.")
        .sample (A, "Tom Low", 1.0f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).mod (M::Env2, pitch (A), st (2.0f))
        .filter (0, FT::LP12, 4000.0f, 0.05f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .env (0, 0.0005f, 0.6f, 0.0f, 0.3f)
        .mono (0.0f, false).velocity (0.6f)
        .reverb (0.15f, 1.0f, 0.4f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "DROP").mod (M::Macro3, envP (1, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "trap", "deep", "percussive", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Bright Tom", "A tight, bright sampled high tom that follows the key you play, for quick fills, tom runs and syncopated percussion in hip-hop and pop beats. Hard hits are brighter; the mod wheel lengthens them. M1 tone, M2 length, M3 drop, M4 room.")
        .sample (A, "Tom High", 1.0f)
        .env (1, 0.0f, 0.08f, 0.0f, 0.08f).mod (M::Env2, pitch (A), st (3.0f))
        .filter (0, FT::HP12, 120.0f, 0.05f)
        .filter (1, FT::LP12, 8000.0f, 0.05f, 0.0f, 0.5f).gain (1, 6.0f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .env (0, 0.0005f, 0.4f, 0.0f, 0.2f)
        .mono (0.0f, false).velocity (0.6f)
        .reverb (0.12f, 0.9f, 0.4f)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "DROP").mod (M::Macro3, envP (1, EnvP::Decay), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "bright", "percussive", "short", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Dusty Hat", "A dusty, muffled open hat tuned down and crunched by a low sample rate, half open: the hat of a boom bap kit, for lo-fi hip-hop. A new hit chokes the last. Every key plays the same drum. Hard hits are brighter; the mod wheel lets it ring longer. M1 dust, M2 tone, M3 length, M4 room.")
        .sample (A, "Open Hat", 1.0f).fixedPitch (A).tune (A, 0, -4)
        .filter (0, FT::HP12, 350.0f, 0.05f)
        .filter (1, FT::LP12, 4500.0f, 0.1f).gain (1, 3.0f)
        .mod (M::Velocity, cut (1), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .env (0, 0.0005f, 0.3f, 0.0f, 0.12f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::Downsample, 0.3f, 0.5f)
        .reverb (0.08f, 0.8f, 0.3f)
        .macro (0, "DUST").mod (M::Macro1, pid::DistDrive, 0.4f)
        .macro (1, "TONE").mod (M::Macro2, cut (1), oct (1.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.3f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "lo-fi", "hip-hop", "vintage", "gritty", "dry", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Wide Clap", "A wide clap spread by a short chorus and room, for the backbeat in hip-hop, R&B, trap and house. Every key plays the same drum. Hard hits are brighter; the mod wheel makes the room bigger. M1 width, M2 room, M3 tone, M4 length.")
        .sample (A, "Clap", 1.0f).fixedPitch (A)
        .filter (0, FT::LP12, 8000.0f, 0.05f).gain (0, 4.0f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::ReverbSize, 0.3f)
        .env (0, 0.0005f, 0.4f, 0.0f, 0.2f)
        .mono (0.0f, false).velocity (0.6f)
        .chorus (0.35f, 1.2f, 0.4f, 12.0f, 0.0f).reverb (0.2f, 1.0f, 0.4f)
        .macro (0, "WIDTH").mod (M::Macro1, pid::ChorusMix, 0.3f).mod (M::Macro1, pid::ChorusDepth, 0.2f)
        .macro (1, "ROOM").mod (M::Macro2, pid::ReverbMix, 0.25f).mod (M::Macro2, pid::ReverbDecay, 0.15f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (1.5f))
        .macro (3, "LENGTH").mod (M::Macro4, envP (0, EnvP::Decay), 0.2f)
        .tags ({ "wide", "percussive", "hip-hop", "trap", "r&b", "bright", "sample", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Sequence: hold a key, the step sequencer plays a drum pattern
    // =========================================================================================
    b.add ("Sequence", "Hat Roll", "Crisp trap hi-hats with rolls: hold a key and they tick in accented sixteenths and roll into quick thirty-second bursts at the end of each half bar. Hard notes are brighter; the mod wheel darkens the hats. M1 tone, M2 length, M3 metal, M4 room.")
        .off (A)
        .noise (NoiseType::White, 1.0f, 0.0f)
        .filter (0, FT::HP12, 5000.0f, 0.15f)
        .filter (1, FT::LP12, 12000.0f, 0.05f).gain (1, 6.0f)
        .seq (0, { 1, -1, -0.3f, -1, 1, -1, -0.3f, -1,   1, -1, -0.3f, -1, -0.2f, -0.4f, 0.2f, 0.6f,
                   1, -1, -0.3f, -1, 1, -1, -0.3f, -1,   1, -0.4f, -0.1f, -0.4f, 0.2f, -0.2f, 0.5f, 1 }, ThirtySecond, SeqMode::Trigger)
        .lfo (0, tick (0.9f), ThirtySecond, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f, M::Seq1)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .mod (M::ModWheel, cut (0), -oct (1.0f))
        .env (0, 0.0005f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f, false)
        .reverb (0.08f, 0.8f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "LENGTH").mod (M::Macro2, pid::AmpLevel, 0.4f, M::Seq1)
        .macro (2, "METAL").mod (M::Macro3, reso (0), 0.4f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "hip-hop", "trap", "rhythmic", "percussive", "bright", "short", "dry", "sequencer", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Rim Pattern", "A syncopated drill rim pattern: hold a key and a short, woody rim click plays the kind of figure drill drums lean on across the bar. The key sets its pitch. Hard notes are brighter; the mod wheel adds a room. M1 tone, M2 length, M3 echo, M4 room.")
        .wave (A, "Triangle", 0.0f, 1.0f).tune (A, 1).phase (A, 0.0f, 0.0f)
        .noise (NoiseType::White, 0.3f, 0.0f)
        .filter (0, FT::BP12, 1200.0f, 0.4f, 0.0f, 0.5f).gain (0, 12.0f)
        .seq (0, { 1, -1, -1, 0.6f,  -1, -1, 1, -1,  -1, 0.6f, 1, -1,  -1, 0.6f, -1, 0.2f }, Sixteenth, SeqMode::Trigger)
        .lfo (0, tick (0.6f), Sixteenth, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f, M::Seq1)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, pid::ReverbMix, 0.25f)
        .env (0, 0.0005f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.3f, 1.0f)
        .delay (EighthD, 0.2f, 0.1f).reverb (0.1f, 0.9f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "LENGTH").mod (M::Macro2, pid::AmpLevel, 0.3f, M::Seq1)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f).mod (M::Macro3, pid::DelayFb, 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbSize, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "hip-hop", "drill", "percussive", "rhythmic", "short", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Shuffle Groove", "A soft, swung shaker groove: hold a key and bursts of noise play a swung sixteenth pattern, loud on the beat and soft between. Hard notes are brighter; the mod wheel swings it harder. M1 tone, M2 swing, M3 length, M4 room.")
        .off (A)
        .noise (NoiseType::White, 1.0f, 0.0f)
        .filter (0, FT::BP12, 5500.0f, 0.3f)
        .seq (0, { 1, -0.4f, 0.2f, -0.4f }, Sixteenth, SeqMode::Trigger).seqSwing (0, 0.3f)
        .lfo (0, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger)
        .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f, M::Seq1)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .mod (M::ModWheel, seqParam (0, SeqP::Swing), 0.3f)
        .env (0, 0.0005f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f, false)
        .reverb (0.1f, 0.8f, 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "SWING").mod (M::Macro2, seqParam (0, SeqP::Swing), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, pid::AmpLevel, 0.3f, M::Seq1)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.25f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "rhythmic", "percussive", "organic", "hip-hop", "soft", "noisy", "dry", "sequencer", "velocity", "mod-wheel", "mono" });
}

} // namespace cnoidal::bank
