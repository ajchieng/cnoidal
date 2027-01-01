// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Templates": five starting points for the roles hip-hop and R&B producers reach for
// most, from the research report's "Three packs and five templates" (reports/Synth factory preset
// banks.md). The first five templates (Init, Basic Saw ...) start from nothing; these start from a
// role. Each is dry (M4 brings in the only space), plays at once and stops quickly, has velocity,
// aftertouch and the mod wheel routed already, and keeps its macros in R8's order: M1 tone, M2
// character, M3 time, M4 space (on the sub, knock). ASK can start from them too.
//
// They are filed as Templates, so `check` holds them to no category's solid limits; each was
// measured against the limits of the role it stands for instead (Bass, Chords, Pad, Bells, Lead):
//   Basic Slide Sub    (Bass) a sine sub with a soft octave and a knock; slides 140 ms between
//                      overlapping notes, Legato, mono
//   Basic Chords       (Chords) a soft triangle-to-saw over a sine, a short bite, chorus above 200 Hz
//   Basic Dry Pad      (Pad) a triangle and a sine that speak at once and hold, a slow filter breath
//   Basic Bell         (Bells) two-operator FM at 1:3.5, the index falling away
//   Basic Breath Lead  (Lead) a triangle and a sine with breath noise at the front, 35 ms glide,
//                      a vibrato that comes in late, MPE slide for more breath
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addRoleTemplates (Bank& b)
{
    b.pack ("Templates");

    b.add ("Templates", "Basic Slide Sub", "A plain slide sub to build a trap, drill or plugg bass from: a sine with a soft octave that settles after a short knock at the front, mono and dry. Overlap notes to slide over about a seventh of a second; notes played apart land clean. M1 tone, M2 drive, M3 length, M4 knock; hard notes drive harder, aftertouch opens it, and the mod wheel adds a slow vibrato.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.28f).tune (B, 1).phase (B, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.02f, 0.0f, 0.02f).mod (M::Env2, pitch (A), st (5.0f)).mod (M::Env2, pitch (B), st (5.0f))
        .filter (0, FT::LP24, 600.0f, 0.1f, 0.0f, 0.3f)
        .env (2, 0.001f, 0.7f, 0.0f, 0.2f).mod (M::Env3, cut (0), oct (2.0f)).mod (M::Env3, level (B), 0.2f)
        .env (0, 0.001f, 1.6f, 0.6f, 0.2f)
        .mono (0.14f, true, true)
        .dist (DistType::Tube, 0.2f, 0.5f)
        .mod (M::Velocity, pid::DistDrive, 0.25f)
        .mod (M::Aftertouch, cut (0), oct (1.0f))
        .wheelVibrato (12.0f, 5.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f)).mod (M::Macro1, level (B), 0.3f)
        .macro (1, "DRIVE").mod (M::Macro2, pid::DistDrive, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "KNOCK").mod (M::Macro4, envP (1, EnvP::Decay), 0.08f)
        .tags ({ "trap", "hip-hop", "sub", "deep", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "glide", "mono" });

    b.add ("Templates", "Basic Chords", "A plain chord sound to build R&B and hip-hop chords from: a soft triangle-to-saw over a sine, a short bite at the front, a touch of chorus above 200 Hz, dry. Play full voicings, ninths and slash chords; it speaks at once and stops in a third of a second. M1 tone, M2 warmth, M3 length, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Tri to Saw", 0.25f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.6f)
        .filter (0, FT::LP12, 2400.0f, 0.1f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.25f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.0f))
        .env (0, 0.003f, 1.2f, 0.7f, 0.3f)
        .voices (8)
        .chorus (0.2f, 0.5f, 0.3f)
        .tape (0.03f, 0.02f, 0.2f, 0.0f, 0.2f)
        .eq (0.0f, -2.0f, 0.0f, 320.0f, 120.0f, 6000.0f, 0.9f)
        .reverb (0.0f, 1.2f, 0.4f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .wheelVibrato (12.0f, 5.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WARMTH").mod (M::Macro2, pid::TapeSat, 0.4f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "warm", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Templates", "Basic Dry Pad", "A plain, dry pad to build a pure R&B or hip-hop pad from: a triangle and a sine that speak at once and hold while the key is down, with a slow breath in the filter. Hold chords; it stops within half a second of letting go. M1 tone, M2 wear, M3 time, M4 space; hard notes and aftertouch are brighter, and the mod wheel adds a soft octave.")
        .wave (A, "Tri to Saw", 0.1f, 0.55f)
        .wave (B, "Sine", 0.0f, 0.45f)
        .wave (C, "Sine", 0.0f, 0.0f).tune (C, 1)
        .filter (0, FT::LP12, 1800.0f, 0.05f, 0.0f, 0.4f)
        .lfo (0, LfoShape::sine(), Bars2, LfoMode::Trigger).mod (M::Lfo1, cut (0), oct (0.5f))
        .env (0, 0.012f, 0.5f, 1.0f, 0.4f)
        .voices (8)
        .tape (0.03f, 0.02f, 0.2f, 0.0f, 0.25f)
        .reverb (0.0f, 1.5f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::ModWheel, level (C), 0.2f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "WEAR").mod (M::Macro2, pid::TapeWow, 0.3f).mod (M::Macro2, pid::TapeAge, 0.4f)
        .macro (2, "TIME").mod (M::Macro3, envP (0, EnvP::Attack), 0.15f).mod (M::Macro3, envP (0, EnvP::Release), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "r&b", "hip-hop", "warm", "soft", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Templates", "Basic Bell", "A plain FM bell to build glassy trap and plugg bells from: two sine operators at 1 to 3.5, the brightness falling away as the note rings, dry. Play single notes and simple shapes high up; it rings for about two seconds. M1 tone, M2 metal, M3 length, M4 space; hard notes are brighter, and the mod wheel adds vibrato.")
        .wave (A, "Sine", 0.0f, 0.8f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 9, 69.0f).phase (B, 0.0f, 0.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.07f)
        .env (1, 0.001f, 1.0f, 0.0f, 0.4f).mod (M::Env2, xmodOf (A), 0.25f)
        .env (0, 0.001f, 1.8f, 0.0f, 0.6f)
        .voices (12)
        .tape (0.0f, 0.0f, 0.15f, 0.0f, 0.2f)
        .reverb (0.0f, 1.5f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .mod (M::Aftertouch, xmodOf (A), 0.1f)
        .wheelVibrato (10.0f, 5.5f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.2f)
        .macro (1, "METAL").mod (M::Macro2, pitch (B), st (1.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f)
        .tags ({ "trap", "hip-hop", "glassy", "clean", "dry", "fm", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Templates", "Basic Breath Lead", "A plain breathy lead to build soft R&B and plugg lines from: a triangle and a sine with a puff of breath at the front of each note, a short glide and a vibrato that comes in late. Play one note at a time; overlapping notes glide, and on an MPE controller sliding up a key breathes harder. M1 tone, M2 breath, M3 length, M4 space; hard notes and aftertouch are brighter and breathier, and the mod wheel adds vibrato.")
        .wave (A, "Triangle", 0.0f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.4f)
        .noise (NoiseType::Pink, 0.08f, 0.5f)
        .filter (0, FT::LP12, 2600.0f, 0.1f, 0.0f, 0.5f)
        .env (2, 0.001f, 0.08f, 0.0f, 0.1f).mod (M::Env3, pid::NoiseLevel, 0.15f)
        .env (0, 0.01f, 0.4f, 0.85f, 0.2f)
        .mono (0.035f, true, true)
        .autoVibrato (12.0f, 5.0f, 0.35f, 0.4f)
        .wheelVibrato (18.0f, 5.5f)
        .tape (0.02f, 0.02f, 0.15f, 0.0f, 0.2f)
        .reverb (0.0f, 1.5f, 0.5f, 0.6f).reverbTone (300.0f, 6000.0f, 30.0f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (0.8f))
        .mod (M::Aftertouch, pid::NoiseLevel, 0.1f)
        .set (pid::MpeOn, 1.0f).mod (M::Slide, pid::NoiseLevel, 0.15f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "BREATH").mod (M::Macro2, pid::NoiseLevel, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Release), 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.25f)
        .tags ({ "r&b", "hip-hop", "soft", "airy", "smooth", "dry", "wavetable", "velocity", "mod-wheel", "aftertouch", "mpe", "mono" });
}

} // namespace cnoidal::bank
