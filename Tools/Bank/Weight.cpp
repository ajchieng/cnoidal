// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Weight": the low end of trap, drill, plugg, rage, R&B and amapiano, from the
// research report's "Three packs and five templates" (reports/Synth factory preset banks.md). It
// is the first pack made after docs/presets-500-plan.md, so every sound in it is held to the plan's
// solid, polished and novelty checks as well as the style guide.
//
// One tuned sub in four behaviours carries most of it. Slides glide 80 to 150 ms in Legato, and
// only between overlapping notes (rule R11), so separate notes land clean. A long ring happens
// while the key is held: every bass stops within 0.8 s of the key. Every bass is mono at the
// bottom, has drive or harmonics above about 100 Hz so it reads on a phone, uses no reverb, and
// keeps its macros in R8's order: M1 tone, M2 character, M3 time, M4 SUB or KNOCK. Nothing is
// named for a drum machine or a genre; the kicks are built on the Kick sample.
//
// The brief, one line per sound (role, then behaviour):
//   Slides     Long Slide (trap and drill: a sine and a soft triangle octave, a knock and a
//              tube; 120 ms), Hollow Slide (drill's dark side: a hollow, odd-harmonic sub with
//              an FM shadow an octave down; 95 ms), Fold Slide (a growling folded sine for hard
//              trap and drill; 140 ms), Velvet Slide (R&B: a warm triangle over a sub an octave
//              down, a slow chorus above 200 Hz; 85 ms; MPE bends and slide)
//   Rings      Ringing Sub (plugg: a long, clean ring under the key, an octave that fades),
//              Humming Sub (a long sub with a soft hum an octave up that reads on small speakers)
//   Split      Split Drive Sub (rage: a clean mono sine under a ladder-driven layer kept above
//              110 Hz), Crushed Split (a clean sine under a stepped, crushed layer above)
//   Kick-bass  Kick Sub (club rap: the Kick sample over a sine that stays on one pitch, short)
//   Long       Long Drive Sub (the long sub with a little distortion ASK was asked for: rings
//              while held, a saw growl that settles, rectifier and tape grit on top; 110 ms)
//   R&B        Plush Sub (a sine with FM harmonics that fade over a long decay), Saw Pluck Sub
//              (a plucky ladder saw over a clean sub an octave down)
//   Knock      Knock Sub (amapiano's knock: FM two octaves up, the index gone in milliseconds,
//              a 10-semitone blip), Blip Knock (a longer octave blip, the modulator at 3:2,
//              sliding between overlapping notes), Muted Knock (a damped, woody knock, the
//              modulator at three times the pitch)
//   Character  Rubbery Sub (a square popping through a resonant ladder and bending into the
//              note, over a pure sub an octave down), Short Thump (a short, punchy sub with a
//              triangle thump on the front), Worn Sub (a warm sub through tape with wow, age
//              and hiss, for boom bap and lo-fi)
//   Drums      Drop Kick (the Kick sample over a sine that drops two octaves into the note,
//              clipped), Round Kick (the Sub Boom sample with the Kick's click, round and
//              long), Bounce Kick (the Kick sample short and bouncy over a sine fixed on G),
//              Rattle Boom (the Sub Boom sample folded into a rattle), Pillow Boom (the Sub
//              Boom sample with no click, soft)
//   Sequence   half-time patterns of roots, octaves and slides, rhythmic gestures with no tune:
//              Octave Hop (root hits and an octave hop that slides back), Slide Steps (long
//              roots sliding up an octave and down), Drop Steps (roots dropping an octave,
//              driven), Knock Steps (FM knocks on the root with an octave answer)
//
// Distinct from the shipped bank (`novelty "Weight"`): `similar` hears a mono bass at the top
// note of its chord, E4, so a bass differs there by its upper harmonics, a sub-octave, a formant
// or the noise on it; the R&B basses carry a sub an octave down, the knocks and Hollow Slide FM
// partials of their own, Humming Sub its hum, Worn Sub its hiss.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addWeight (Bank& b)
{
    b.pack ("Weight");

    // =========================================================================================
    // Slides: Legato, glide only between overlapping notes, 80-150 ms
    // =========================================================================================
    b.add ("Bass", "Long Slide", "A long, deep sub for trap and drill slides: a sine with a soft triangle an octave up and a short knock at the front, warmed by a tube. Overlap two notes to slide between them over about a tenth of a second; notes played apart land without a slide, and the low end stays mono. M1 tone, M2 drive, M3 length, M4 knock; hard notes drive harder and the mod wheel adds a slow vibrato.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.025f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (7.0f)).mod (M::Env2, pitch (B), st (7.0f))
        .filter (0, FT::LP24, 700.0f, 0.1f, 0.0f, 0.35f)
        .env (2, 0.001f, 0.5f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (1.5f))
        .env (0, 0.001f, 2.2f, 0.55f, 0.22f)
        .mono (0.12f, true, true)
        .dist (DistType::Tube, 0.3f, 0.55f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.2f)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .wheelVibrato (12.0f, 5.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (B), 0.3f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.08f)
        .tags ({ "trap", "drill", "hip-hop", "sub", "deep", "warm", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Hollow Slide", "A dark, hollow sub for drill's colder side: a rounded square, all odd harmonics, under a closed filter, over a pure sine, with a faint shadow an octave down from a modulator at one and a half times the pitch. Overlap notes for a slide of about a tenth of a second, play them apart for clean landings; play low and slow. M1 tone, M2 hollow, M3 length, M4 sub; hard notes and aftertouch make it squarer, and the mod wheel opens it.")
        .wave (A, "Clipped Sine", 0.55f, 0.75f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 0, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.06f)
        .sub (SubShape::Sine, 0, 0.5f)
        .env (1, 0.0005f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (5.0f))
        .filter (0, FT::LP24, 400.0f, 0.15f, 0.0f, 0.5f)
        .env (2, 0.001f, 0.5f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (1.2f))
        .env (0, 0.001f, 1.8f, 0.6f, 0.2f)
        .mono (0.095f, true, true)
        .dist (DistType::SoftClip, 0.25f, 0.5f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.35f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::Aftertouch, pos (A), 0.2f)
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "HOLLOW").mod (M::Macro2, pos (A), 0.35f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.2f)
        .tags ({ "drill", "trap", "dark", "deep", "hollow", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "glide", "mono" });

    b.add ("Bass", "Fold Slide", "A growling, folded sub for hard trap and drill slides: a sine folded back on itself into a buzz above a clean floor. Overlap notes for a slow slide of about a seventh of a second; notes played apart land straight. M1 tone, M2 fold, M3 length, M4 sub; hard notes fold harder, and the mod wheel opens the top.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.25f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (2, 0.001f, 0.6f, 0.0f, 0.2f).mod (M::Env3, level (B), 0.3f)
        .sub (SubShape::Sine, 0, 0.3f)
        .env (1, 0.0005f, 0.03f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (7.0f)).mod (M::Env2, pitch (B), st (7.0f))
        .env (0, 0.001f, 2.0f, 0.6f, 0.22f)
        .mono (0.14f, true, true)
        .dist (DistType::SineFold, 0.55f, 0.5f)
        .fxFilter (FT::LP24, 2200.0f, 0.1f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.3f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .mod (M::ModWheel, pid::FxfCutoff, oct (1.5f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, level (B), 0.25f)
        .macro (1, "FOLD").mod (M::Macro2, pid::DistDrive, 0.2f).mod (M::Macro2, pid::DistLevel, 0.08f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.4f)
        .tags ({ "trap", "drill", "hip-hop", "gritty", "aggressive", "deep", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Velvet Slide", "A warm, smooth R&B bass that slides: a soft triangle over a sine and a sub an octave down, a touch of chorus above 200 Hz, mono below. Overlap notes for a gentle slide and play them apart for clean steps; on an MPE controller, bend a held note to slide by hand and slide up the key to open it. M1 tone, M2 warmth, M3 length, M4 sub; hard notes and aftertouch open it, and the mod wheel adds a slow vibrato.")
        .wave (A, "Triangle", 0.0f, 1.0f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.5f).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.3f)
        .filter (0, FT::LP12, 550.0f, 0.05f, 0.0f, 0.5f)
        .env (1, 0.001f, 0.6f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (2.0f))
        .env (0, 0.002f, 1.2f, 0.75f, 0.18f)
        .mono (0.085f, true, true)
        .chorus (0.25f, 0.5f, 0.35f)
        .stereo (1.0f, 200.0f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.25f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .set (pid::MpeOn, 1.0f).mod (M::Slide, cut (0), oct (1.0f))
        .wheelVibrato (10.0f, 4.5f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WARMTH").mod (M::Macro2, pid::TapeSat, 0.4f).mod (M::Macro2, level (A), 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.4f)
        .tags ({ "r&b", "hip-hop", "smooth", "warm", "soft", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mpe", "glide", "mono" });

    // =========================================================================================
    // Rings: the length is under the key; the key's release is short
    // =========================================================================================
    b.add ("Bass", "Ringing Sub", "A long, clean, ringing sub for plugg and soft trap: a pure sine that rings out for seconds while the key is held, with an octave that fades in the first moment so it speaks on small speakers. Hold notes for the ring and let go to stop it; overlap them for a short slide. M1 tone, M2 warmth, M3 ring, M4 knock; hard notes bring more octave, and the mod wheel adds a slow vibrato.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.12f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (2, 0.001f, 0.8f, 0.0f, 0.2f).mod (M::Env3, level (B), 0.4f)
        .env (1, 0.0005f, 0.015f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (3.0f))
        .env (0, 0.001f, 4.5f, 0.0f, 0.25f)
        .mono (0.08f, true, true)
        .tape (0.0f, 0.0f, 0.15f, 0.0f, 0.1f)
        .mod (M::Velocity, level (B), 0.1f)
        .wheelVibrato (10.0f, 5.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, level (B), 0.2f)
        .macro (1, "WARMTH").mod (M::Macro2, pid::TapeSat, 0.5f)
        .macro (2, "RING").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.08f)
        .tags ({ "trap", "hip-hop", "sub", "clean", "long", "smooth", "deep", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Humming Sub", "A long, warm sub with a soft hum on top, for trap and R&B: a sine that rings while held, and a vowel-like hum above it that carries on phones and laptops. Hold notes to let it ring, overlap them for a slide. M1 tone, M2 vowel, M3 length, M4 sub; hard notes open the hum toward an ah, aftertouch brings it forward, and the mod wheel opens it.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Hum to Ah", 0.0f, 0.5f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (2, 0.001f, 0.7f, 0.0f, 0.2f).mod (M::Env3, pos (B), 0.5f)
        .sub (SubShape::Sine, -1, 0.0f)
        .filter (0, FT::LP12, 1500.0f, 0.05f, 0.0f, 0.3f)
        .env (1, 0.0005f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (4.0f))
        .env (0, 0.001f, 3.0f, 0.3f, 0.25f)
        .mono (0.07f, true, true)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, pos (B), 0.3f)
        .mod (M::Aftertouch, level (B), 0.15f)
        .mod (M::ModWheel, pos (B), 0.5f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "VOWEL").mod (M::Macro2, pos (B), 0.6f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.4f)
        .tags ({ "trap", "r&b", "deep", "warm", "long", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "glide", "mono" });

    // =========================================================================================
    // Split: a clean mono sub below about 80 Hz, a driven layer above
    // =========================================================================================
    b.add ("Bass", "Split Drive Sub", "A heavy, split sub for rage, phonk and Brazilian funk: a clean mono sine holds the floor while a buzzing layer above it is driven hard through a ladder filter and kept above 110 Hz. Play it hard and low; overlap notes for a slide. M1 tone, M2 drive, M3 length, M4 sub; hard notes push the driven layer, and the mod wheel opens it.")
        .wave (A, "Sine", 0.0f, 0.75f).phase (A, 0.0f, 0.0f).direct (A)
        .wave (B, "Tri to Saw", 0.5f, 0.55f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 6000.0f, 0.2f, 0.7f, 0.0f)
        .filter (1, FT::HP12, 110.0f, 0.1f, 0.0f, 0.6f)
        .env (2, 0.001f, 0.6f, 0.0f, 0.2f).mod (M::Env3, pos (B), 0.3f)
        .env (1, 0.0005f, 0.025f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (7.0f)).mod (M::Env2, pitch (B), st (7.0f))
        .env (0, 0.001f, 1.6f, 0.7f, 0.2f)
        .mono (0.1f, true, true)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.2f)
        .mod (M::Velocity, level (B), 0.2f)
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, pos (B), 0.45f)
        .macro (1, "DRIVE").mod (M::Macro2, driveOf (0), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.13f)
        .tags ({ "trap", "hip-hop", "aggressive", "dirty", "sub", "deep", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Crushed Split", "A clean sub with a crushed, stepped layer above it, for phonk and dark trap: the floor stays a round mono sine while the top rattles like a cheap sampler. Play it low; overlap notes for a slide. M1 tone, M2 crush, M3 length, M4 sub; hard notes and the mod wheel crush harder.")
        .wave (A, "Sine", 0.0f, 0.8f).phase (A, 0.0f, 0.0f).direct (A)
        .wave (B, "Bit Crush", 0.6f, 0.7f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP24, 6000.0f, 0.1f, 0.5f, 0.3f)
        .filter (1, FT::HP12, 120.0f, 0.1f, 0.0f, 0.6f)
        .env (1, 0.0005f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (5.0f)).mod (M::Env2, pitch (B), st (5.0f))
        .env (0, 0.001f, 1.4f, 0.65f, 0.2f)
        .mono (0.09f, true, true)
        .tape (0.0f, 0.0f, 0.15f, 0.0f, 0.3f)
        .mod (M::Velocity, pos (B), 0.2f)
        .mod (M::ModWheel, pos (B), 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "CRUSH").mod (M::Macro2, pos (B), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.25f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.15f)
        .tags ({ "trap", "hip-hop", "gritty", "digital", "sub", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    // =========================================================================================
    // A kick-bass on one pitch
    // =========================================================================================
    b.add ("Bass", "Kick Sub", "A short kick-bass for Jersey club and club rap: the Kick sample's click over a sine that stays on one pitch from start to finish, with no drop. Play the bouncing kick pattern on one key, or move it to follow the chords. M1 tone, M2 punch, M3 length, M4 knock; hard notes knock harder, and the mod wheel lengthens it.")
        .sample (A, "Kick", 0.55f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.85f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP24, 2500.0f, 0.05f)
        .env (0, 0.0005f, 0.45f, 0.0f, 0.12f).envShape (0, 0.0f, -0.3f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.35f, 0.6f)
        .transient (0.2f, -0.2f, 0.5f)
        .mod (M::Velocity, level (A), 0.3f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "PUNCH").mod (M::Macro2, pid::TransAttack, 0.12f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "KNOCK").mod (M::Macro4, level (A), 0.35f)
        .tags ({ "hip-hop", "house", "punchy", "percussive", "short", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // A long sub with a little distortion
    // =========================================================================================
    b.add ("Bass", "Long Drive Sub", "A long sub with a little distortion for trap and drill: a sine with a knock at the front rings for seconds while the key is held, a saw growl settles under a closing filter, and a rectifier and tape put an audible grit on top while the bottom stays round and mono. Hold notes for the long ring, overlap them to slide over about a tenth of a second. M1 tone, M2 drive, M3 length, M4 knock; hard notes and the mod wheel drive it harder.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Saw", 0.0f, 0.2f).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.035f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .filter (0, FT::LP24, 350.0f, 0.1f, 0.0f, 0.3f)
        .env (2, 0.001f, 0.9f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (3.0f))
        .env (0, 0.001f, 3.5f, 0.45f, 0.25f)
        .mono (0.11f, true, true)
        .dist (DistType::Rectify, 0.3f, 0.35f, 0.7f)
        .tape (0.0f, 0.0f, 0.45f, 0.0f, 0.3f)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .mod (M::ModWheel, pid::DistDrive, 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (2.0f)).mod (M::Macro1, level (B), 0.15f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.08f)
        .tags ({ "trap", "drill", "hip-hop", "sub", "long", "gritty", "deep", "dry", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    // =========================================================================================
    // Round R&B basses
    // =========================================================================================
    b.add ("Bass", "Plush Sub", "A round, plush R&B bass: a sine whose FM harmonics bloom at the front and fade over a long decay into a pure tone. Play it legato and let notes ring; it suits slow jams and neo-soul lines. M1 tone, M2 bloom, M3 length, M4 sub; hard notes and aftertouch bloom brighter, and the mod wheel keeps the harmonics in.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .env (2, 0.001f, 1.1f, 0.0f, 0.3f).mod (M::Env3, xmodOf (A), 0.18f)
        .sub (SubShape::Sine, -1, 0.0f)
        .filter (0, FT::LP12, 2000.0f, 0.05f, 0.0f, 0.4f)
        .env (0, 0.002f, 2.8f, 0.35f, 0.22f)
        .mono (0.05f, true, true)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.3f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::Aftertouch, xmodOf (A), 0.12f)
        .mod (M::ModWheel, envP (2, EnvP::Sustain), 0.4f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.1f)
        .macro (1, "BLOOM").mod (M::Macro2, envP (2, EnvP::Decay), 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.4f)
        .tags ({ "r&b", "hip-hop", "warm", "smooth", "soft", "dry", "fm", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    b.add ("Bass", "Saw Pluck Sub", "A plucky R&B bass: a saw snapping open through a ladder filter on every note over a clean sub an octave down. Play short, bouncy lines; legato notes carry on without a new pluck. M1 tone, M2 snap, M3 length, M4 sub; hard notes and aftertouch open it, and the mod wheel adds resonance.")
        .wave (A, "Saw", 0.0f, 0.8f)
        .sub (SubShape::Sine, -1, 0.6f, true)
        .filter (0, FT::LadderLP24, 400.0f, 0.35f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.18f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (3.2f))
        .env (0, 0.001f, 0.9f, 0.45f, 0.15f)
        .mono (0.04f, true, true)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.25f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::ModWheel, reso (0), 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "SNAP").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.15f)
        .tags ({ "r&b", "hip-hop", "plucky", "warm", "analog", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    // =========================================================================================
    // FM knocks for amapiano, named for what they do
    // =========================================================================================
    b.add ("Bass", "Knock Sub", "A woody FM knock over a short sub, the knocking bass of amapiano and afro house: the modulator sits two octaves up and is gone in milliseconds, and each note blips up ten semitones and settles. Play syncopated patterns, one note at a time; every note knocks afresh. M1 tone, M2 wood, M3 decay, M4 knock; hard notes knock harder, and the mod wheel lengthens the tail.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.12f)
        .env (2, 0.0005f, 0.02f, 0.0f, 0.01f).mod (M::Env3, xmodOf (A), 0.5f)
        .env (1, 0.0005f, 0.03f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (10.0f)).mod (M::Env2, pitch (B), st (10.0f))
        .filter (0, FT::LP24, 3000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.0005f, 0.55f, 0.0f, 0.08f).envShape (0, 0.0f, -0.2f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.3f, 0.5f)
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.2f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.12f)
        .macro (1, "WOOD").mod (M::Macro2, envP (2, EnvP::Decay), 0.1f)
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.08f)
        .tags ({ "afro", "house", "percussive", "punchy", "short", "dry", "fm", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Blip Knock", "A bouncy FM knock with a long blip, for amapiano and afro house: each note jumps up an octave and drops back into a short, round body, and overlapping notes slide while still knocking. Play off-beat patterns and overlap notes for the slides. M1 tone, M2 blip, M3 decay, M4 knock; hard notes blip longer, and the mod wheel adds bite.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 0, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.12f)
        .env (2, 0.0005f, 0.025f, 0.0f, 0.02f).mod (M::Env3, xmodOf (A), 0.45f)
        .env (1, 0.0005f, 0.045f, 0.0f, 0.03f).mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f))
        .filter (0, FT::LP24, 2600.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.0005f, 0.5f, 0.0f, 0.1f).envShape (0, 0.0f, -0.25f, -0.3f)
        .mono (0.07f, false, true)
        .dist (DistType::Tube, 0.35f, 0.5f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.04f)
        .mod (M::ModWheel, xmodOf (A), 0.2f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.12f)
        .macro (1, "BLIP").mod (M::Macro2, envP (1, EnvP::Decay), 0.12f)
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.13f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (2, EnvP::Decay), 0.1f)
        .tags ({ "afro", "house", "punchy", "percussive", "dry", "fm", "wavetable", "velocity", "mod-wheel", "glide", "mono" });

    b.add ("Bass", "Muted Knock", "A damped, woody FM knock for amapiano's quieter grooves: the modulator at three times the pitch strikes for a few milliseconds through a closed filter, and the note dies fast. Play tight, busy patterns; it stays out of the way of the drums. M1 tone, M2 thud, M3 decay, M4 knock; hard notes open it, and the mod wheel lengthens it.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 7).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.1f)
        .env (2, 0.0005f, 0.008f, 0.0f, 0.01f).mod (M::Env3, xmodOf (A), 0.35f)
        .env (1, 0.0005f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (5.0f)).mod (M::Env2, pitch (B), st (5.0f))
        .sub (SubShape::Sine, 0, 0.4f)
        .filter (0, FT::LP24, 700.0f, 0.1f, 0.0f, 0.5f)
        .env (0, 0.0005f, 0.4f, 0.0f, 0.06f).envShape (0, 0.0f, -0.3f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.45f, 0.5f)
        .transient (0.3f, -0.4f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.12f)
        .macro (1, "THUD").mod (M::Macro2, envP (2, EnvP::Decay), 0.1f)
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.14f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.06f)
        .tags ({ "afro", "house", "dark", "percussive", "short", "dry", "fm", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Character basses with body
    // =========================================================================================
    b.add ("Bass", "Rubbery Sub", "A rubbery bass with a full body, for R&B, funk and bouncy hip-hop: a square pops through a resonant ladder filter and bends down into every note, over a pure sub an octave down that keeps the weight. Play short, bouncing lines; overlap notes for a rubbery slide. M1 tone, M2 bounce, M3 length, M4 sub; hard notes and aftertouch pop wider, and the mod wheel adds resonance.")
        .wave (A, "Square", 0.0f, 0.5f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.6f, true)
        .filter (0, FT::LadderLP24, 280.0f, 0.5f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (2.8f))
        .env (2, 0.0005f, 0.08f, 0.0f, 0.05f).mod (M::Env3, pitch (A), st (4.0f))
        .env (0, 0.001f, 0.6f, 0.5f, 0.15f)
        .mono (0.07f, false, true)
        .dist (DistType::SoftClip, 0.2f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .mod (M::ModWheel, reso (0), 0.25f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BOUNCE").mod (M::Macro2, envP (2, EnvP::Decay), 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.12f)
        .tags ({ "r&b", "hip-hop", "punchy", "warm", "analog", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "glide", "mono" });

    b.add ("Bass", "Short Thump", "A short, punchy bass with real weight, for trap, drill and boom bap: a sine sub with a triangle thump an octave up on the front, gone before the next hit. Play tight, short notes on the kick or between kicks. M1 tone, M2 punch, M3 length, M4 knock; hard notes thump harder, and the mod wheel lengthens it.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (2, 0.0005f, 0.08f, 0.0f, 0.05f).mod (M::Env3, level (B), 0.3f)
        .env (1, 0.0005f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (9.0f)).mod (M::Env2, pitch (B), st (9.0f))
        .env (0, 0.0005f, 0.45f, 0.0f, 0.07f).envShape (0, 0.0f, -0.1f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.3f, 0.55f)
        .transient (0.25f, -0.5f, 0.5f)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, level (B), 0.2f)
        .macro (1, "PUNCH").mod (M::Macro2, pid::TransAttack, 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.06f)
        .tags ({ "hip-hop", "trap", "punchy", "short", "deep", "sub", "dry", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Bass", "Worn Sub", "A warm, worn sub for boom bap, lo-fi and R&B: a sine and a soft harmonic layer run through tape with a little wow, age and hiss, solid at the bottom and dusty on top. Play laid-back lines; it sits under sampled loops. M1 tone, M2 wear, M3 length, M4 sub; hard notes and aftertouch open it, and the mod wheel adds wow.")
        .wave (A, "Sine", 0.0f, 0.8f).phase (A, 0.0f, 0.0f).direct (A)
        .wave (B, "Tube Bass", 0.8f, 0.45f).phase (B, 0.0f, 0.0f)
        .env (2, 0.001f, 0.6f, 0.0f, 0.2f).mod (M::Env3, level (B), 0.35f)
        .filter (0, FT::LP12, 1500.0f, 0.05f, 0.0f, 0.4f)
        .env (0, 0.002f, 1.5f, 0.6f, 0.2f)
        .mono (0.03f, true, true)
        .tape (0.12f, 0.05f, 0.5f, 0.1f, 0.55f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::ModWheel, pid::TapeWow, 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, pid::TapeAge, -0.4f)
        .macro (1, "WEAR").mod (M::Macro2, pid::TapeAge, 0.3f).mod (M::Macro2, pid::TapeWow, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.17f)
        .tags ({ "lo-fi", "hip-hop", "warm", "vintage", "deep", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mono" });

    // =========================================================================================
    // Drums: sub kicks on the Kick and Sub Boom samples
    // =========================================================================================
    b.add ("Drums", "Drop Kick", "A deep trap sub kick: the Kick sample's click over a sine that drops two octaves into the note, clipped so the boom carries, tuned by the key you play. Play it as the kick and the bass at once, one note at a time; a new hit cuts the last. M1 tone, M2 drive, M3 length, M4 knock; hard hits click harder, and the mod wheel lengthens the boom.")
        .sample (A, "Kick", 0.6f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.9f).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.09f, 0.0f, 0.05f).envShape (1, 0.0f, -0.4f, 0.0f).mod (M::Env2, pitch (B), st (24.0f))
        .filter (0, FT::LP24, 6000.0f, 0.05f)
        .env (0, 0.0005f, 1.1f, 0.0f, 0.25f).envShape (0, 0.0f, -0.3f, -0.4f)
        .mono (0.0f, false)
        .dist (DistType::HardClip, 0.3f, 0.5f)
        .mod (M::Velocity, level (A), 0.3f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), -oct (2.0f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.22f)
        .macro (3, "KNOCK").mod (M::Macro4, level (A), 0.3f)
        .tags ({ "trap", "hip-hop", "sub", "deep", "punchy", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Round Kick", "A round, long sub kick for drill and dark trap: the tuned Sub Boom sample with the Kick sample's click on top, warmed by tape, tuned by the key you play. Play it on the bass line's notes; a new hit cuts the last. M1 tone, M2 warmth, M3 length, M4 knock; hard hits click harder, and the mod wheel lengthens it.")
        .sample (A, "Sub Boom", 0.85f)
        .sample (B, "Kick", 0.35f).fixedPitch (B)
        .filter (0, FT::LP24, 3000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.0005f, 1.8f, 0.0f, 0.3f).envShape (0, 0.0f, -0.25f, -0.4f)
        .mono (0.0f, false)
        .tape (0.0f, 0.0f, 0.4f, 0.0f, 0.3f)
        .mod (M::Velocity, level (B), 0.3f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WARMTH").mod (M::Macro2, pid::TapeSat, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.3f)
        .macro (3, "KNOCK").mod (M::Macro4, level (B), 0.35f)
        .tags ({ "drill", "hip-hop", "deep", "sub", "smooth", "dry", "sample", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Bounce Kick", "A short, bouncy sub kick for Jersey club and club rap: the Kick sample punched up by a transient shaper over a low sine that stays on one pitch. Every key plays the same drum; play the bouncing pattern on one key. M1 tone, M2 punch, M3 length, M4 sub; hard hits are louder and punchier, and the mod wheel lengthens it.")
        .sample (A, "Kick", 0.6f).fixedPitch (A)
        .wave (B, "Sine", 0.0f, 0.8f).tune (B, -2, 7).fixedPitch (B).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP24, 7000.0f, 0.05f)
        .env (0, 0.0005f, 0.32f, 0.0f, 0.1f).envShape (0, 0.0f, -0.35f, -0.3f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.3f, 0.5f)
        .transient (0.25f, -0.4f, 0.5f)
        .mod (M::Velocity, level (A), 0.3f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), -oct (2.0f))
        .macro (1, "PUNCH").mod (M::Macro2, pid::TransAttack, 0.15f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.4f)
        .tags ({ "hip-hop", "house", "punchy", "short", "percussive", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Rattle Boom", "A distorted, rattling sub boom for phonk, Brazilian funk and hard trap: the tuned Sub Boom sample folded until it buzzes, with a clean sine under it. Play it on the bass line's notes, one at a time; a new hit cuts the last. M1 tone, M2 drive, M3 length, M4 sub; hard hits rattle harder, and the mod wheel lengthens it.")
        .sample (A, "Sub Boom", 0.8f)
        .wave (B, "Sine", 0.0f, 0.2f).phase (B, 0.0f, 0.0f)
        .env (0, 0.0005f, 1.3f, 0.0f, 0.25f).envShape (0, 0.0f, -0.3f, -0.4f)
        .mono (0.0f, false)
        .dist (DistType::Fold, 0.6f, 0.7f)
        .fxFilter (FT::LP24, 6000.0f, 0.1f)
        .mod (M::Velocity, pid::DistDrive, 0.3f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .macro (0, "TONE").mod (M::Macro1, pid::FxfCutoff, oct (1.5f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.4f)
        .tags ({ "trap", "hip-hop", "gritty", "dirty", "aggressive", "sub", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Drums", "Pillow Boom", "A soft, round sub boom for R&B and lo-fi beats: the tuned Sub Boom sample with its click filtered away and warmed by tape, so it lands like a pillow. Play it on the bass line's notes; a new hit cuts the last. M1 tone, M2 warmth, M3 length, M4 sub; hard hits are brighter, and the mod wheel lengthens it.")
        .sample (A, "Sub Boom", 0.9f)
        .wave (B, "Sine", 0.0f, 0.0f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LP12, 300.0f, 0.05f, 0.0f, 0.5f)
        .env (0, 0.002f, 1.4f, 0.0f, 0.3f).envShape (0, 0.0f, -0.25f, -0.4f)
        .mono (0.0f, false)
        .tape (0.03f, 0.02f, 0.35f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.3f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WARMTH").mod (M::Macro2, pid::TapeSat, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.3f)
        .macro (3, "SUB").mod (M::Macro4, level (B), 0.3f)
        .tags ({ "r&b", "lo-fi", "hip-hop", "soft", "deep", "warm", "dry", "sample", "wavetable", "velocity", "mod-wheel", "mono" });

    // =========================================================================================
    // Sequences: half-time patterns of roots, octaves and slides; rhythm, no tune
    // =========================================================================================
    b.add ("Sequence", "Octave Hop", "A half-time trap bass pattern from one held key: root hits with space between them and an octave hop that slides back down, two bars long. Hold the root of the chord; it follows the song's tempo. M1 tone, M2 drive, M3 slide, M4 sub; hard notes are brighter, and the mod wheel adds drive.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.15f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .sub (SubShape::Sine, -1, 0.0f)
        .filter (0, FT::LP24, 1200.0f, 0.1f, 0.0f, 0.35f)
        .seq (0, { 1, -1, -1, 1,  -1, -1, 1, 1,  1, -1, -1, -1,  1, -1, 1, -1 }, Eighth, SeqMode::Trigger)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .seq (1, { 0, 0, 0, 0,  0, 0, 1, 1,  0, 0, 0, 0,  0, 0, 1, 0 }, Eighth, SeqMode::Trigger).seqSlides (1, { 7, 9, 15, 16 }, 0.5f)
        .mod (M::Seq2, pitch (A), st (12.0f)).mod (M::Seq2, pitch (B), st (12.0f))
        .lfo (0, LfoShape::pulseDecay(), Eighth, LfoMode::Trigger).modUni (M::Lfo1, cut (0), oct (1.5f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.15f)
        .mono (0.0f)
        .dist (DistType::Tube, 0.25f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pid::DistDrive, 0.3f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (B), 0.25f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "SLIDE").mod (M::Macro3, seqParam (1, SeqP::Glide), 0.4f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.4f)
        .tags ({ "trap", "hip-hop", "rhythmic", "sub", "deep", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Slide Steps", "A half-time drill bass pattern from one held key: long roots that slide up an octave and back down, slow enough to hear every bend. Hold the root note; it follows the song's tempo. M1 tone, M2 hollow, M3 slide, M4 sub; hard notes are brighter, and the mod wheel opens it.")
        .wave (A, "Clipped Sine", 0.45f, 0.7f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Sine, 0, 0.5f)
        .filter (0, FT::LP24, 650.0f, 0.15f, 0.0f, 0.45f)
        .seq (0, { 1, 1, 1, -1,  1, 1, -1, -1,  1, 1, 1, 1,  -1, 1, 1, -1 }, Eighth, SeqMode::Trigger)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .seq (1, { 0, 0, 1, 1,  1, 0, 0, 0,  0, 0, 0, 1,  1, 1, 0, 0 }, Eighth, SeqMode::Trigger).seqSlides (1, { 3, 6, 12, 15 }, 0.8f)
        .mod (M::Seq2, pitch (A), st (12.0f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.15f)
        .mono (0.0f)
        .dist (DistType::SoftClip, 0.2f, 0.4f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.35f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "HOLLOW").mod (M::Macro2, pos (A), 0.35f)
        .macro (2, "SLIDE").mod (M::Macro3, seqParam (1, SeqP::Glide), 0.2f)
        .macro (3, "SUB").mod (M::Macro4, pid::SubLevel, 0.2f)
        .tags ({ "drill", "trap", "rhythmic", "dark", "hollow", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Drop Steps", "A driven, half-time bass pattern for hard trap and rage from one held key: roots that drop an octave and climb back, with room between the hits. Hold the root of the chord; it follows the song's tempo. M1 tone, M2 drive, M3 slide, M4 sub; hard notes drive harder, and the mod wheel opens it.")
        .wave (A, "Sine", 0.0f, 0.7f).phase (A, 0.0f, 0.0f).direct (A)
        .wave (B, "Tri to Saw", 0.6f, 0.75f).phase (B, 0.0f, 0.0f)
        .filter (0, FT::LadderLP24, 1400.0f, 0.2f, 0.6f, 0.0f)
        .filter (1, FT::HP12, 100.0f, 0.1f, 0.0f, 0.6f)
        .seq (0, { 1, -1, 1, -1,  -1, 1, 1, -1,  1, -1, -1, 1,  -1, -1, 1, 1 }, Eighth, SeqMode::Trigger)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .seq (1, { 1, 1, 0, 0,  0, 0, 0, 0,  1, 1, 0, 0,  0, 0, 0, 1 }, Eighth, SeqMode::Trigger).seqSlides (1, { 3, 11, 16 }, 0.5f)
        .mod (M::Seq2, pitch (A), -st (12.0f)).mod (M::Seq2, pitch (B), -st (12.0f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.15f)
        .mono (0.0f)
        .mod (M::Velocity, driveOf (0), 0.2f)
        .mod (M::ModWheel, cut (0), oct (1.5f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DRIVE").mod (M::Macro2, driveOf (0), 0.35f)
        .macro (2, "SLIDE").mod (M::Macro3, seqParam (1, SeqP::Glide), 0.4f)
        .macro (3, "SUB").mod (M::Macro4, level (A), 0.12f)
        .tags ({ "trap", "hip-hop", "rhythmic", "aggressive", "dirty", "dry", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });

    b.add ("Sequence", "Knock Steps", "A syncopated FM knock pattern for amapiano and afro house from one held key: woody knocks on the root, an octave answer, and slides between them. Hold the root note; it follows the song's tempo. M1 tone, M2 drive, M3 slide, M4 knock; hard notes knock harder, and the mod wheel opens it.")
        .wave (A, "Sine", 0.0f, 0.85f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.02f)
        .lfo (0, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger).modUni (M::Lfo1, xmodOf (A), 0.35f)
        .seq (0, { 1, -1, -1, 1,  -1, -1, 1, -1,  -1, 1, -1, -1,  1, -1, 1, -1 }, Sixteenth, SeqMode::Trigger)
        .amp (0.0f).modUni (M::Seq1, pid::AmpLevel, 1.0f)
        .seq (1, { 0, 0, 0, 0,  0, 0, 0, 0,  0, 1, 1, 1,  0, 0, 0, 0 }, Sixteenth, SeqMode::Trigger).seqSlides (1, { 10, 13 }, 0.5f)
        .mod (M::Seq2, pitch (A), st (12.0f)).mod (M::Seq2, pitch (B), st (12.0f))
        .filter (0, FT::LP24, 2500.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.12f)
        .mono (0.0f)
        .dist (DistType::SoftClip, 0.25f, 0.45f)
        .mod (M::Velocity, xmodOf (A), 0.15f)
        .mod (M::ModWheel, cut (0), oct (1.0f))
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "SLIDE").mod (M::Macro3, seqParam (1, SeqP::Glide), 0.4f)
        .macro (3, "KNOCK").mod (M::Macro4, xmodOf (A), 0.25f)
        .tags ({ "afro", "house", "rhythmic", "percussive", "dry", "fm", "sequencer", "wavetable", "velocity", "mod-wheel", "mono" });
}

} // namespace cnoidal::bank
