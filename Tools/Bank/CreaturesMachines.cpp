// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory pack "Creatures & Machines", pack 20 of docs/presets-500-plan.md: synthesised animals
// (birds, frogs, insects, a whale, a wolf, a purr) and machines (an engine you can play, a servo, a
// turbine, hum, a television's whine, a server room, a Geiger counter, telephone and modem tones,
// interface sounds). The bank had one animal, a cricket, and no machine that could be played.
//
// It leans on what the bank barely uses: amplitude modulation (a croak, a purr, a cicada's
// audio-rate buzz, an error buzz), the Random source and sample-and-hold LFOs (a new chirp, rate or
// click pattern every note), the mod wheel as a speed (the engine, the Geiger counter's density, a
// bird's song), and formant glides (a gull, a wolf, a whale). Three samples were made for it in
// Source/Engine/TextureFactory.cpp: Bird Chirps, Frog and Insect, and Engine.
//
// Creature and machine sounds are easily small and gimmicky, so each one here is built to be
// played and to sit in a track: every voice has a layer for body under its character (a low sine,
// a croak's throat, an engine's crank rumble, a fan's hum), saturation or tape for density, the low
// end kept mono, and tails kept short (M3 TIME and M4 SPACE add length and room). Nothing plays a
// tune: the sequences are rhythm, scattered pitch and fixed telephone tones.
//
// The brief, one line per sound:
//   FX         Songbird (FM chirps with a random contour each note, over the Bird Chirps sample),
//              Bullfrog (a deep croak: a formant 'o' under AM), Bat Clicks (high FM clicks sweeping
//              down, quickening), Hoot (a soft two-tone hoot), Gull Cry (a formant glide with a
//              crack), Servo (a robot servo whining as it moves), Modem (a handshake screech: FM
//              and noise bursts in sequence), Soft Notify (a short, soft interface tone), Error
//              Buzz (a low square under AM, twice), Turbine Spool (a turbine spooling up)
//   Texture    Dawn Chorus (many birds at random: grains of chirps), Tree Frogs (pulsing croaks
//              gated at random rates), Cicada Swell (a cicada's buzz, AM at 300 Hz, swelling under
//              the mod wheel), Insect Swarm (a granular swarm moving across the stereo field),
//              Purring (a low purr: AM at 25 Hz on noise and a sine), Mains Hum (hum and its
//              harmonics, the key sets the base), CRT Whine (a tube television's whine and static),
//              Server Room (fans and drive whir, steady)
//   Lead       Whale Call (a gliding sine-formant call, MPE), Wolf Howl (a formant 'oo' gliding up
//              and falling away), Engine Drone (an engine you can play: the key is the gear, the
//              wheel the speed)
//   Sequence   Geiger Clicks (random clicks whose density follows the wheel), Dial Tones
//              (telephone dual tones stepped by S1), Dot Matrix (a printer head's irregular
//              bursts, pitch scattered)
//   Drums      Confirm Click (an interface confirm: a tick and a tiny tone)
//
// Material pending: Mains Hum and Modem are built on oscillators until the Mains Hum sample
// (pack 7, Concrete & Steel) and the Modem sample (pack 11, Microsound) are on the same branch.
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

namespace
{
    // Two hoots, the second a little later and longer, then silence (one-shot).
    LfoShape twoHoots()
    {
        LfoShape s;
        s.add (0.0f, 0.0f, 0.3f); s.add (0.05f, 1.0f); s.add (0.28f, 0.9f, -0.3f); s.add (0.36f, 0.0f); s.add (0.46f, 0.0f, 0.3f);
        s.add (0.52f, 1.0f); s.add (0.84f, 0.85f, -0.3f); s.add (0.98f, 0.0f); s.add (1.0f, 0.0f);
        return s;
    }

    // Steps down for the second hoot (one-shot, with the shape above).
    LfoShape secondHootLower()
    {
        LfoShape s;
        s.add (0.0f, 0.0f); s.add (0.44f, 0.0f); s.add (0.46f, 1.0f); s.add (1.0f, 1.0f);
        return s;
    }

    // Two short buzzes (one-shot).
    LfoShape twoBuzzes()
    {
        LfoShape s;
        s.add (0.0f, 1.0f); s.add (0.36f, 1.0f); s.add (0.37f, 0.0f); s.add (0.5f, 0.0f); s.add (0.51f, 1.0f); s.add (0.92f, 1.0f);
        s.add (0.93f, 0.0f); s.add (1.0f, 0.0f);
        return s;
    }

    // A click: full at once, gone within a sixth of the cycle.
    LfoShape click()
    {
        LfoShape s;
        s.add (0.0f, 1.0f, -0.85f); s.add (0.16f, 0.0f); s.add (1.0f, 0.0f);
        return s;
    }

    // A tick with a body: full at once, falling away over 40 % of the cycle.
    LfoShape tick()
    {
        LfoShape s;
        s.add (0.0f, 1.0f, -0.6f); s.add (0.4f, 0.0f); s.add (1.0f, 0.0f);
        return s;
    }

    // A printer head's burst: held for half the step, then gone.
    LfoShape burst()
    {
        LfoShape s;
        s.add (0.0f, 1.0f); s.add (0.45f, 0.85f, 0.4f); s.add (0.6f, 0.0f); s.add (1.0f, 0.0f);
        return s;
    }

    // A purr's stroke: a quick rise and a slower fall, then a breath of silence.
    LfoShape purrStroke()
    {
        LfoShape s;
        s.add (0.0f, 0.0f, -0.4f); s.add (0.2f, 1.0f, 0.3f); s.add (0.75f, 0.1f); s.add (1.0f, 0.0f);
        return s;
    }
}

void addCreaturesMachines (Bank& b)
{
    b.pack ("Creatures & Machines");

    // =========================================================================================
    // FX
    // =========================================================================================
    b.add ("FX", "Songbird", "A songbird you can play: an FM chirp whose sweep and trill are new on every note, over real calls from the Bird Chirps sample that start somewhere different each time. Hold a key and it keeps singing; lower keys make a bigger, slower bird, and the mod wheel makes it sing faster. M1 tone, M2 chirp, M3 echo, M4 space.")
        .sample (A, "Bird Chirps", 0.6f).mod (M::Random, pos (A), 0.9f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 2).phase (B, 0.0f, 1.0f)
        .wave (C, "Sine", 0.0f, 0.0f).tune (C, 3)
        .xmod (B, XmodMode::FM, XmodSrc::OscC, 0.28f)
        .env (1, 0.0f, 0.08f, 0.0f, 0.05f).mod (M::Env2, pitch (B), st (9.0f), M::Random)
        .lfoHz (0, LfoShape::sawDown(), 8.5f).modUni (M::Lfo1, pitch (B), st (5.0f))
        .lfoHz (1, LfoShape::square(), 8.5f).modUni (M::Lfo2, level (B), 0.75f)
        .lfoHz (2, LfoShape::square(), 8.5f).lfoRandom (2, false).mod (M::Lfo3, pitch (B), st (4.0f))
        .mod (M::ModWheel, lfoRate (0), rateX2 * 1.2f).mod (M::ModWheel, lfoRate (1), rateX2 * 1.2f).mod (M::ModWheel, lfoRate (2), rateX2 * 1.2f)
        .mod (M::Velocity, xmodOf (B), 0.15f)
        .filter (0, FT::LP12, 6500.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.004f, 0.0f, 1.0f, 0.3f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.2f)
        .chorus (0.25f, 0.4f, 0.4f, 9.0f, 0.1f)
        .delay (EighthD, 0.2f, 0.0f)
        .reverb (0.1f, 1.4f, 0.55f, 0.5f).reverbTone (200.0f, 9000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "CHIRP").mod (M::Macro2, xmodOf (B), 0.2f).mod (M::Macro2, level (A), 0.05f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "cinematic", "organic", "bright", "fm", "sample", "velocity", "mod-wheel" });

    b.add ("FX", "Bullfrog", "A deep bullfrog croak you can play: a buzzing pulse through a formant 'o', pulsed about twelve times a second, over the croak of the Frog and Insect sample and a low sine for weight. Play it low, around C1 to C3; each croak pulses at a slightly different rate, and the mod wheel quickens it. M1 tone, M2 pulse, M3 length, M4 space.")
        .sample (A, "Frog and Insect", 0.9f).tune (A, -1)
        .wave (B, "Glottal", 0.3f, 0.95f).tune (B, -1)
        .wave (C, "Sine", 0.0f, 0.55f).tune (C, -2).direct (C)
        .filter (0, FT::Formant, 720.0f, 0.55f, 0.15f, 0.2f).morph (0, 0.78f).gain (0, 6.0f)
        .lfoHz (0, LfoShape::sine(), 12.0f).modUni (M::Lfo1, level (B), -0.6f).modUni (M::Lfo1, level (C), -0.25f)
        .mod (M::Random, lfoRate (0), rateX2 * 0.5f)
        .mod (M::ModWheel, lfoRate (0), rateX2)
        .env (1, 0.0f, 1.2f, 0.0f, 0.2f).mod (M::Env2, pitch (B), -st (2.0f)).mod (M::Env2, pitch (C), -st (2.0f))
        .mod (M::Velocity, cut (0), oct (0.4f))
        .env (0, 0.01f, 1.8f, 0.0f, 0.25f)
        .dist (DistType::Tube, 0.45f, 0.55f)
        .comp (-20.0f, 3.0f, 4.0f, 8.0f, 120.0f)
        .tape (0.0f, 0.05f, 0.3f, 0.0f, 0.2f)
        .reverb (0.08f, 1.2f, 0.5f, 0.6f).reverbTone (200.0f, 6000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.35f)).mod (M::Macro1, pid::DistDrive, 0.1f)
        .macro (1, "PULSE").mod (M::Macro2, lfoRate (0), rateX2 * 1.5f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.08f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "cinematic", "experimental", "organic", "deep", "dark", "sample", "wavetable", "velocity", "mod-wheel" });

    b.add ("FX", "Bat Clicks", "High FM clicks that each sweep down, quickening into a bat's feeding buzz while the key is held, with a woody tick under every click and a slow flit across the stereo field. Hold a key for the buzz and let go to stop it; the mod wheel makes the clicks faster from the start. M1 tone, M2 rate, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.0f).tune (A, 3)
        .wave (C, "Sine", 0.0f, 0.0f).tune (C, 3, 7)
        .xmod (A, XmodMode::FM, XmodSrc::OscC, 0.45f)
        .wave (B, "Triangle", 0.0f, 0.0f).tune (B, 1)
        .noise (NoiseType::Brown, 0.18f, -0.3f, false, 0.5f)
        .lfoHz (0, tick(), 9.0f).modUni (M::Lfo1, level (A), 0.85f).modUni (M::Lfo1, level (B), 0.7f)
        .lfoHz (1, LfoShape::sawDown(), 9.0f).modUni (M::Lfo2, pitch (A), st (12.0f)).modUni (M::Lfo2, pitch (C), st (12.0f))
        .env (1, 3.0f, 0.1f, 1.0f, 0.2f).envShape (1, 0.4f, 0.0f, 0.0f)
        .mod (M::Env2, lfoRate (0), rateX2 * 1.6f).mod (M::Env2, lfoRate (1), rateX2 * 1.6f)
        .mod (M::ModWheel, lfoRate (0), rateX2).mod (M::ModWheel, lfoRate (1), rateX2)
        .lfoHz (2, LfoShape::sine(), 0.35f).lfoRandom (2, true).mod (M::Lfo3, panOf (A), 0.7f)
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .filter (0, FT::LP12, 9000.0f, 0.1f)
        .env (0, 0.002f, 0.0f, 1.0f, 0.15f)
        .dist (DistType::SoftClip, 0.4f, 0.5f)
        .comp (-26.0f, 6.0f, 8.0f, 0.5f, 60.0f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.15f)
        .delay (Sixteenth, 0.25f, 0.0f)
        .reverb (0.1f, 1.2f, 0.4f, 0.5f).reverbTone (250.0f, 10000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, xmodOf (A), 0.35f)
        .macro (1, "RATE").mod (M::Macro2, lfoRate (0), rateX2).mod (M::Macro2, lfoRate (1), rateX2)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "cinematic", "experimental", "percussive", "glitchy", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("FX", "Hoot", "A soft two-tone hoot, as an owl calls at night: a round 'oo' with breath in it, the second hoot a tone lower, over a warm sine an octave down. Each key hoots once at its own pitch, so a few notes apart make a pair of owls answering; hard notes are breathier and the mod wheel adds a slow waver. M1 tone, M2 breath, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.8f).tune (A, 1)
        .wave (B, "Triangle", 0.0f, 0.35f).tune (B, 1)
        .wave (C, "Sine", 0.0f, 0.45f).direct (C)
        .noise (NoiseType::Pink, 0.12f, -0.2f, false, 0.3f)
        .filter (0, FT::Formant, 1100.0f, 0.5f, 0.0f, 0.5f).morph (0, 1.0f)
        .amp (0.0f)
        .lfoHz (0, twoHoots(), 0.75f, LfoMode::OneShot).modUni (M::Lfo1, pid::AmpLevel, 1.0f)
        .lfoHz (1, secondHootLower(), 0.75f, LfoMode::OneShot)
        .modUni (M::Lfo2, pitch (A), -st (2.0f)).modUni (M::Lfo2, pitch (B), -st (2.0f)).modUni (M::Lfo2, pitch (C), -st (2.0f))
        .mod (M::Velocity, pid::NoiseLevel, 0.15f)
        .env (0, 0.02f, 0.0f, 1.0f, 0.3f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.25f)
        .delay (QuarterD, 0.25f, 0.0f)
        .reverb (0.12f, 1.6f, 0.6f, 0.6f).reverbTone (200.0f, 6000.0f, 40.0f)
        .stereo (0.9f, 200.0f)
        .drift (2)
        .wheelVibrato (20.0f, 4.5f)
        .macro (0, "TONE").mod (M::Macro1, level (B), 0.3f).mod (M::Macro1, cut (0), oct (0.1f))
        .macro (1, "BREATH").mod (M::Macro2, pid::NoiseLevel, 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "cinematic", "soft", "warm", "organic", "velocity", "mod-wheel" });

    b.add ("FX", "Gull Cry", "A gull's cry: a raw voice that leaps up and falls away while its vowel glides from 'ee' to 'ow', with a crack of rasp at the top, over a warm body an octave down. Each key cries once at its own pitch; hard notes leap higher, and the mod wheel makes the crack rougher. M1 tone, M2 crack, M3 echo, M4 space.")
        .wave (A, "Glottal", 0.6f, 0.8f).tune (A, 2)
        .wave (B, "Saw", 0.0f, 0.35f).tune (B, 1).unison (B, 2, 0.08f, 0.5f, 0.6f)
        .wave (C, "Sine", 0.0f, 0.4f).tune (C, 1).direct (C)
        .filter (0, FT::Formant, 1250.0f, 0.55f, 0.2f, 0.3f).morph (0, 0.78f)
        .env (1, 0.1f, 0.55f, 0.0f, 0.2f).envShape (1, -0.3f, 0.2f, 0.0f)
        .mod (M::Env2, pitch (A), st (7.0f)).mod (M::Env2, pitch (B), st (7.0f)).mod (M::Env2, pitch (C), st (7.0f))
        .env (2, 0.0f, 0.45f, 0.0f, 0.2f).mod (M::Env3, morphOf (0), -0.45f)
        .env (3, 0.004f, 0.07f, 0.0f, 0.05f).e (3, EnvP::Delay, 0.1f)
        .xmod (A, XmodMode::FM, XmodSrc::Noise, 0.0f).mod (M::Env4, xmodOf (A), 0.55f).mod (M::Env4, pitch (A), st (4.0f))
        .mod (M::ModWheel, xmodOf (A), 0.3f)
        .mod (M::Velocity, pitch (A), st (2.0f)).mod (M::Velocity, pitch (B), st (2.0f))
        .env (0, 0.008f, 0.9f, 0.0f, 0.2f)
        .dist (DistType::Tube, 0.3f, 0.45f)
        .tape (0.0f, 0.05f, 0.25f, 0.0f, 0.2f)
        .delay (QuarterD, 0.25f, 0.0f)
        .reverb (0.1f, 1.5f, 0.6f, 0.5f).reverbTone (200.0f, 8000.0f, 35.0f)
        .stereo (1.0f, 200.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.3f))
        .macro (1, "CRACK").mod (M::Macro2, xmodOf (A), 0.3f).mod (M::Macro2, pid::DistDrive, 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.15f).mod (M::Macro3, pid::DelayFb, 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "cinematic", "ambient", "bright", "gritty", "organic", "wavetable", "velocity", "mod-wheel" });

    b.add ("FX", "Servo", "A robot servo moving: a motor's whine that spins up, holds and winds down, its gears grinding against it, over the motor's low hum. Each key is one movement at its own pitch, a little different every time; hard notes move further, and the mod wheel loads the motor so it grinds slower. M1 tone, M2 grind, M3 length, M4 space.")
        .wave (A, "Square", 0.0f, 0.55f).tune (A, 1)
        .wave (B, "Saw", 0.0f, 0.35f).tune (B, 1, 7)
        .wave (C, "Sine", 0.0f, 0.6f).tune (C, -1).direct (C)
        .noise (NoiseType::White, 0.06f, 0.2f)
        .env (1, 0.15f, 0.5f, 0.6f, 0.25f).envShape (1, 0.3f, -0.3f, 0.0f)
        .mod (M::Env2, pitch (A), st (12.0f)).mod (M::Env2, pitch (B), st (12.0f)).mod (M::Env2, pitch (C), st (12.0f))
        .mod (M::Random, pitch (A), st (2.0f)).mod (M::Random, pitch (B), st (2.0f))
        .mod (M::Velocity, envP (1, EnvP::Attack), 0.05f)
        .lfoHz (0, LfoShape::triangle(), 38.0f).modUni (M::Lfo1, level (A), -0.45f).modUni (M::Lfo1, level (B), -0.3f)
        .mod (M::Env2, lfoRate (0), rateX2 * 1.5f)
        .mod (M::ModWheel, lfoRate (0), -rateX2).mod (M::ModWheel, pitch (A), -st (5.0f))
        .filter (0, FT::LP24, 3200.0f, 0.3f, 0.2f, 0.5f)
        .env (0, 0.01f, 1.1f, 0.0f, 0.15f)
        .dist (DistType::Tube, 0.3f, 0.4f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.15f)
        .reverb (0.07f, 1.0f, 0.4f, 0.5f).reverbTone (250.0f, 8000.0f, 20.0f)
        .stereo (0.8f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "GRIND").mod (M::Macro2, level (B), 0.15f).mod (M::Macro2, pid::DistDrive, 0.1f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.1f).mod (M::Macro3, envP (1, EnvP::Decay), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "game", "cinematic", "metallic", "digital", "wavetable", "velocity", "mod-wheel" });

    b.add ("FX", "Modem", "A dial-up handshake: an answer tone, then FM chirps and bursts of data noise stepping through a fixed sequence, through a telephone line's band with a little saturation. Hold a key for the whole screech; the key moves it up or down, and the mod wheel makes the screech harsher. M1 tone, M2 screech, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.75f).tune (A, 4)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 4, 7)
        .wave (C, "Triangle", 0.0f, 0.5f).tune (C, 1, 5)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .noise (NoiseType::White, 0.0f, 0.1f, false, 0.6f)
        .seq (0, { 0.0f, 0.0f, 0.0f, 0.0f, -0.55f, 0.3f, -0.55f, 0.3f, -0.8f, 0.45f, -0.2f, 0.7f, 0.1f, -0.4f, 0.6f, -0.1f }, Sixteenth, SeqMode::OneShot)
        .mod (M::Seq1, pitch (A), st (12.0f)).mod (M::Seq1, pitch (C), st (7.0f))
        .seq (1, { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 0.2f, 0.5f, 0.3f, 0.8f, 1.0f, 0.7f, 1.0f, 0.9f }, Sixteenth, SeqMode::OneShot)
        .modUni (M::Seq2, xmodOf (A), 0.7f).modUni (M::Seq2, pid::NoiseLevel, 0.5f)
        .mod (M::ModWheel, xmodOf (A), 0.25f)
        .mod (M::Velocity, pid::NoiseLevel, 0.1f)
        .filter (0, FT::BP12, 1700.0f, 0.15f, 0.0f, 0.4f)
        .filter (1, FT::LP24, 3600.0f, 0.1f)
        .env (0, 0.003f, 0.0f, 1.0f, 0.12f)
        .dist (DistType::Tube, 0.35f, 0.5f)
        .tape (0.0f, 0.05f, 0.3f, 0.05f, 0.3f)
        .delay (Eighth, 0.2f, 0.0f)
        .reverb (0.06f, 0.9f, 0.3f, 0.5f).reverbTone (300.0f, 6000.0f, 20.0f)
        .stereo (0.8f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (1), oct (1.0f)).mod (M::Macro1, cut (0), oct (0.5f))
        .macro (1, "SCREECH").mod (M::Macro2, xmodOf (A), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "experimental", "game", "digital", "glitchy", "noisy", "fm", "sequencer", "velocity", "mod-wheel" });

    b.add ("FX", "Soft Notify", "A short, soft interface tone for a notification: a round sine that rises into place with a faint bell of FM over it and a warm octave below, gone in a third of a second. Play it where a message lands or a step completes; hard notes ring brighter. M1 tone, M2 bell, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.8f).tune (A, 2)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 3)
        .wave (C, "Sine", 0.0f, 0.55f).tune (C, 1)
        .xmod (B, XmodMode::FM, XmodSrc::OscA, 0.12f)
        .env (1, 0.0f, 0.045f, 0.0f, 0.03f).mod (M::Env2, pitch (A), -st (4.0f)).mod (M::Env2, pitch (B), -st (4.0f)).mod (M::Env2, pitch (C), -st (4.0f))
        .mod (M::Velocity, level (B), 0.25f)
        .filter (0, FT::LP12, 7000.0f, 0.05f)
        .env (0, 0.003f, 0.32f, 0.0f, 0.2f).envShape (0, 0.0f, -0.4f, -0.3f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.1f)
        .delay (Sixteenth, 0.2f, 0.0f)
        .reverb (0.08f, 1.0f, 0.4f, 0.5f).reverbTone (250.0f, 9000.0f, 25.0f)
        .stereo (0.9f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f)).mod (M::Macro1, level (C), -0.2f)
        .macro (1, "BELL").mod (M::Macro2, xmodOf (B), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.06f).mod (M::Macro4, pid::ReverbDecay, 0.08f).mod (M::Macro4, level (C), 0.08f)
        .tags ({ "game", "pop", "clean", "soft", "fm", "wavetable", "velocity" });

    b.add ("FX", "Error Buzz", "An interface error buzz, twice: a low square and a rough saw an octave up, chopped by amplitude modulation about thirty times a second, driven and dark. Play it an octave or two down for a fuller buzz; hard notes drive it harder. M1 tone, M2 buzz, M3 echo, M4 space.")
        .wave (A, "Square", 0.0f, 0.75f).tune (A, -1)
        .wave (B, "Saw", 0.0f, 0.45f).tune (B, 0, 0, 14.0f)
        .wave (C, "Sine", 0.0f, 0.5f).tune (C, -1).direct (C)
        .amp (0.0f)
        .lfoHz (0, twoBuzzes(), 2.4f, LfoMode::OneShot).modUni (M::Lfo1, pid::AmpLevel, 1.0f)
        .lfoHz (1, LfoShape::square(), 31.0f).modUni (M::Lfo2, level (A), -0.5f).modUni (M::Lfo2, level (B), -0.35f)
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .filter (0, FT::LP24, 1900.0f, 0.2f, 0.1f, 0.4f)
        .env (0, 0.002f, 0.0f, 1.0f, 0.08f)
        .dist (DistType::Tube, 0.45f, 0.6f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.15f)
        .delay (Sixteenth, 0.2f, 0.0f)
        .reverb (0.06f, 0.8f, 0.3f, 0.5f).reverbTone (250.0f, 7000.0f, 20.0f)
        .stereo (0.8f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "BUZZ").mod (M::Macro2, lfoRate (1), rateX2)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "game", "hip-hop", "gritty", "aggressive", "digital", "wavetable", "velocity" });

    b.add ("FX", "Turbine Spool", "A turbine spooling up while the key is held: the blades' whine climbing two octaves over a roar of air and a deep rumble that rises with it, through a slow jet-like sweep; let go and it winds down. The mod wheel opens the throttle further and hard notes start it with more air. M1 tone, M2 whine, M3 spool, M4 space.")
        .wave (A, "Saw", 0.0f, 0.5f).tune (A, -1)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, 0)
        .wave (C, "Sine", 0.0f, 0.6f).tune (C, -2).direct (C)
        .noise (NoiseType::Pink, 0.45f, -0.1f)
        .env (1, 3.6f, 0.1f, 1.0f, 1.6f).envShape (1, 0.45f, 0.0f, -0.3f)
        .mod (M::Env2, pitch (A), st (24.0f)).mod (M::Env2, pitch (B), st (24.0f)).mod (M::Env2, pitch (C), st (7.0f))
        .mod (M::Env2, cut (0), oct (2.5f))
        .mod (M::ModWheel, pitch (A), st (5.0f)).mod (M::ModWheel, pitch (B), st (5.0f)).mod (M::ModWheel, cut (0), oct (0.8f))
        .mod (M::Velocity, pid::NoiseLevel, 0.15f)
        .filter (0, FT::BP12, 500.0f, 0.2f, 0.0f, 0.3f)
        .env (0, 0.25f, 0.0f, 1.0f, 1.4f)
        .flanger (0.3f, 0.12f, 0.5f, 0.4f, 0.5f)
        .dist (DistType::Tape, 0.3f, 0.4f)
        .tape (0.0f, 0.0f, 0.3f, 0.0f, 0.2f)
        .reverb (0.08f, 1.4f, 0.5f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "WHINE").mod (M::Macro2, level (B), 0.2f).mod (M::Macro2, level (A), 0.08f)
        .macro (2, "SPOOL").mod (M::Macro3, envP (1, EnvP::Attack), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "cinematic", "game", "noisy", "evolving", "wavetable", "velocity", "mod-wheel" });

    // =========================================================================================
    // Texture: held, so each keeps a bed under its creatures
    // =========================================================================================
    b.add ("Texture", "Dawn Chorus", "Many birds at once at first light: grains of the Bird Chirps sample fired at random, a slower, lower flock under them and a warm, quiet air, never the same twice. Hold a note or two as a bed; the key sets how high the birds sing, and the mod wheel gathers more of them. M1 tone, M2 flock, M3 echo, M4 space.")
        .grain (A, "Bird Chirps", 0.5f, 0.16f, 36.0f, 0.75f).cloud (A, 1.0f, 0.06f, 0.0f, 0.9f, 0.0f, 0.1f).tune (A, 0, 5)
        .grain (B, "Bird Chirps", 0.5f, 0.3f, 10.0f, 0.55f).cloud (B, 1.0f, 0.05f, 0.0f, 0.7f, 0.0f, 0.15f).tune (B, -1)
        .env (1, 0.0f, 0.3f, 0.0f, 0.1f).mod (M::Env2, oscParam (A, OscP::GrnDensity), 0.15f)
        .noise (NoiseType::Brown, 0.25f, -0.3f, false, 0.0f)
        .mod (M::ModWheel, oscParam (A, OscP::GrnDensity), 0.15f)
        .filter (0, FT::LP12, 4200.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.005f, 0.0f, 1.0f, 0.4f)
        .eq (2.0f, 1.5f, -2.0f, 500.0f, 150.0f, 6000.0f)
        .comp (-24.0f, 3.0f, 3.0f, 2.0f, 120.0f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.2f)
        .delay (QuarterD, 0.25f, 0.0f)
        .reverb (0.1f, 1.5f, 0.6f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "FLOCK").mod (M::Macro2, oscParam (A, OscP::GrnDensity), 0.08f).mod (M::Macro2, level (B), 0.08f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "cinematic", "organic", "airy", "evolving", "granular", "mod-wheel" });

    b.add ("Texture", "Tree Frogs", "A night pond of tree frogs: grains of their calls from the Frog and Insect sample, a formant buzz pulsed on and off at rates that wander, and distant bullfrogs under them for weight. Hold a note or two as a bed; the key sets the frogs' pitch, and the mod wheel quickens the pulsing. M1 tone, M2 pulse, M3 echo, M4 space.")
        .grain (A, "Frog and Insect", 0.2f, 0.12f, 18.0f, 0.6f).cloud (A, 0.06f, 0.15f, 0.0f, 0.9f, 0.0f, 0.4f)
        .wave (B, "Glottal", 0.5f, 0.55f).tune (B, 1)
        .grain (C, "Frog and Insect", 0.07f, 0.25f, 7.0f, 0.55f).cloud (C, 0.06f, 0.1f, 0.0f, 0.6f, 0.0f, 0.5f).tune (C, -1)
        .filter (0, FT::Formant, 1100.0f, 0.45f, 0.1f, 0.3f).morph (0, 0.35f)
        .lfoHz (0, LfoShape::square(), 7.0f).modUni (M::Lfo1, level (B), -0.5f)
        .lfoHz (1, LfoShape::sine(), 1.2f).lfoRandom (1, false).mod (M::Lfo2, lfoRate (0), rateX2 * 1.2f)
        .mod (M::Random, lfoRate (0), rateX2 * 0.6f)
        .mod (M::ModWheel, lfoRate (0), rateX2)
        .env (0, 0.005f, 0.0f, 1.0f, 0.35f)
        .dist (DistType::Tube, 0.2f, 0.4f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.2f)
        .fxFilter (FT::LP12, 5000.0f, 0.05f)
        .chorus (0.25f, 0.25f, 0.35f, 10.0f, 0.1f)
        .delay (EighthD, 0.25f, 0.0f)
        .reverb (0.1f, 1.5f, 0.6f, 0.5f).reverbTone (200.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.15f)).mod (M::Macro1, pid::FxfCutoff, 0.15f)
        .macro (1, "PULSE").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "organic", "rhythmic", "evolving", "granular", "wavetable", "mod-wheel" });

    b.add ("Texture", "Cicada Swell", "A summer cicada: a buzzing saw amplitude-modulated at about 300 Hz through a band-pass, with grains of a real cicada's song and a warm heat haze under it, swelling in slow waves. Hold a note or two; the mod wheel swells it louder and sweeps the band up, as a chorus of cicadas rises. M1 tone, M2 buzz, M3 echo, M4 space.")
        .wave (A, "Saw", 0.0f, 0.7f).tune (A, 1)
        .wave (C, "Sine", 0.0f, 0.0f).tune (C, 0, 2).fixedPitch (C)
        .xmod (A, XmodMode::AM, XmodSrc::OscC, 0.85f)
        .grain (B, "Frog and Insect", 0.66f, 0.2f, 22.0f, 0.5f).cloud (B, 0.1f, 0.05f, 0.0f, 0.9f, 0.0f, 0.4f).tune (B, -1).toFilter2 (B)
        .noise (NoiseType::Brown, 0.3f, -0.2f, false, 0.0f).set (pid::NoiseFilterBal, 1.0f)
        .filter (0, FT::BP12, 1100.0f, 0.25f, 0.15f, 0.4f)
        .filter (1, FT::LP12, 3500.0f, 0.1f)
        .parallel()
        .lfoHz (0, LfoShape::sine(), 0.18f).lfoPhase (0, 0.25f).mod (M::Lfo1, level (A), 0.12f).mod (M::Lfo1, cut (0), oct (0.35f))
        .mod (M::ModWheel, cut (0), oct (1.0f)).mod (M::ModWheel, level (A), 0.15f).mod (M::ModWheel, level (B), 0.2f)
        .env (0, 0.01f, 0.0f, 1.0f, 0.4f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.25f)
        .chorus (0.3f, 0.25f, 0.35f, 10.0f, 0.1f)
        .delay (EighthD, 0.25f, 0.0f)
        .reverb (0.08f, 1.4f, 0.6f, 0.5f).reverbTone (250.0f, 7000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "BUZZ").mod (M::Macro2, xmodOf (A), 0.15f).mod (M::Macro2, pitch (C), st (3.0f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "cinematic", "organic", "noisy", "evolving", "granular", "wavetable", "mod-wheel" });

    b.add ("Texture", "Insect Swarm", "A buzzing swarm drifting across the stereo field: grains of insect song from the Frog and Insect sample scattered over a wide, wavering buzz of wings that gives the swarm its weight. Hold a note or two; the key sets the buzz, and the mod wheel thickens the swarm and brings it closer. M1 tone, M2 swarm, M3 echo, M4 space.")
        .grain (A, "Frog and Insect", 0.8f, 0.06f, 55.0f, 0.55f).cloud (A, 0.25f, 0.3f, 0.0f, 0.8f, 0.0f, 0.4f).tune (A, -1)
        .wave (B, "Saw", 0.0f, 0.7f).unison (B, 7, 0.45f, 0.8f, 0.7f)
        .wave (C, "Sine", 0.0f, 0.45f).tune (C, -1).direct (C)
        .filter (0, FT::Formant, 1000.0f, 0.4f, 0.1f, 0.3f).morph (0, 0.3f)
        .lfoHz (0, LfoShape::sine(), 0.3f).lfoRandom (0, true).mod (M::Lfo1, panOf (A), 0.8f).mod (M::Lfo1, panOf (B), 0.5f)
        .lfoHz (1, LfoShape::sine(), 0.8f).lfoRandom (1, true).mod (M::Lfo2, pitch (B), st (1.0f)).mod (M::Lfo2, morphOf (0), 0.05f)
        .lfoHz (2, LfoShape::triangle(), 28.0f).modUni (M::Lfo3, level (B), -0.25f)
        .mod (M::ModWheel, oscParam (A, OscP::GrnDensity), 0.15f).mod (M::ModWheel, detuneOf (B), 0.2f)
        .env (0, 0.01f, 0.0f, 1.0f, 0.4f)
        .dist (DistType::SoftClip, 0.25f, 0.4f)
        .comp (-22.0f, 3.0f, 3.0f, 5.0f, 150.0f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.2f)
        .fxFilter (FT::LP12, 5500.0f, 0.05f)
        .delay (EighthD, 0.25f, 0.0f)
        .reverb (0.08f, 1.4f, 0.6f, 0.5f).reverbTone (200.0f, 8000.0f, 30.0f)
        .stereo (1.0f, 200.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f)).mod (M::Macro1, pid::FxfCutoff, 0.15f)
        .macro (1, "SWARM").mod (M::Macro2, oscParam (A, OscP::GrnDensity), 0.08f).mod (M::Macro2, detuneOf (B), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "cinematic", "experimental", "noisy", "wide", "evolving", "granular", "unison", "mod-wheel" });

    b.add ("Texture", "Purring", "A big cat's low purr: a sine an octave down, a triangle and dark noise, amplitude-modulated about 25 times a second, rising and falling with each breath in and out. Hold it low under a beat as a warm, moving bed; the mod wheel deepens the rumble. M1 tone, M2 rumble, M3 breath, M4 space.")
        .wave (A, "Sine", 0.0f, 0.75f).tune (A, -1)
        .wave (B, "Triangle", 0.0f, 0.4f)
        .noise (NoiseType::Brown, 0.55f, -0.2f, false, 0.0f)
        .filter (0, FT::LP24, 700.0f, 0.15f, 0.1f, 0.5f)
        .lfoHz (0, purrStroke(), 25.0f).modUni (M::Lfo1, pid::AmpLevel, -0.55f)
        .lfoHz (1, LfoShape::sine(), 0.42f).lfoPhase (1, 0.25f)
        .mod (M::Lfo2, lfoRate (0), rateX2 * 0.25f).mod (M::Lfo2, cut (0), oct (0.4f)).mod (M::Lfo2, pid::NoiseLevel, 0.1f)
        .mod (M::ModWheel, pid::NoiseLevel, 0.2f).mod (M::ModWheel, cut (0), oct (0.5f))
        .env (0, 0.01f, 0.0f, 1.0f, 0.35f)
        .dist (DistType::Tube, 0.3f, 0.5f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.25f)
        .chorus (0.3f, 0.2f, 0.35f, 14.0f, 0.1f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (250.0f, 5000.0f, 25.0f)
        .stereo (0.8f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "RUMBLE").mod (M::Macro2, pid::NoiseLevel, 0.12f).mod (M::Macro2, level (A), 0.1f)
        .macro (2, "BREATH").mod (M::Macro3, lfoRate (1), -rateX2 * 0.5f).mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "lo-fi", "warm", "deep", "organic", "wavetable", "mod-wheel" });

    b.add ("Texture", "Mains Hum", "Electrical mains hum: a fundamental, its buzzing double and a thin rasp of odd harmonics, beating slowly and crackling now and then, thick and warm rather than clean. The key sets the base of the hum, so it can sit on a track's root; the mod wheel makes it buzz harder. M1 tone, M2 buzz, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.75f).tune (A, -1)
        .wave (B, "Clipped Sine", 0.7f, 0.55f).tune (B, 0, 0, 0.8f)
        .wave (C, "Square", 0.0f, 0.25f).tune (C, 0, 0, -0.6f)
        .noise (NoiseType::Crackle, 0.08f, 0.0f, false, 0.5f)
        .filter (0, FT::LP24, 2400.0f, 0.15f, 0.2f, 0.4f)
        .lfoHz (0, LfoShape::sine(), 0.13f).lfoPhase (0, 0.25f).mod (M::Lfo1, level (C), 0.15f).mod (M::Lfo1, cut (0), oct (0.3f))
        .mod (M::ModWheel, pid::DistDrive, 0.3f).mod (M::ModWheel, level (C), 0.2f)
        .env (0, 0.01f, 0.0f, 1.0f, 0.3f)
        .dist (DistType::SoftClip, 0.35f, 0.5f)
        .tape (0.05f, 0.05f, 0.3f, 0.05f, 0.3f)
        .chorus (0.3f, 0.15f, 0.35f, 14.0f, 0.1f)
        .delay (Eighth, 0.2f, 0.0f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (250.0f, 6000.0f, 25.0f)
        .stereo (0.8f, 200.0f)
        .drift (1)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "BUZZ").mod (M::Macro2, level (C), 0.25f).mod (M::Macro2, pid::DistDrive, 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "industrial", "experimental", "dark", "gritty", "noisy", "wavetable", "mod-wheel" });

    b.add ("Texture", "CRT Whine", "An old tube television left on: the set's high whine near the top of hearing, warm static that flickers, and the low buzz of its hum underneath. The key sets the buzz and the static's colour while the whine stays put; the mod wheel turns the static up. M1 tone, M2 whine, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.3f).tune (A, 4, 12).fixedPitch (A).o (A, OscP::Coarse, 10.9f).direct (A)
        .wave (B, "Saw", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Clipped Sine", 0.6f, 0.4f)
        .noise (NoiseType::Pink, 0.45f, -0.3f, false, 0.6f)
        .filter (0, FT::LP24, 1500.0f, 0.15f, 0.1f, 0.5f)
        .lfoHz (0, LfoShape::square(), 11.0f).lfoRandom (0, false).mod (M::Lfo1, pid::NoiseLevel, 0.15f).mod (M::Lfo1, cut (0), oct (0.3f))
        .lfoHz (1, LfoShape::sine(), 0.13f).lfoPhase (1, 0.25f).mod (M::Lfo2, level (C), 0.1f).mod (M::Lfo2, cut (0), oct (0.3f))
        .mod (M::ModWheel, pid::NoiseLevel, 0.25f)
        .env (0, 0.01f, 0.0f, 1.0f, 0.3f)
        .dist (DistType::Tube, 0.25f, 0.4f)
        .tape (0.05f, 0.05f, 0.3f, 0.1f, 0.35f)
        .chorus (0.3f, 0.2f, 0.35f, 12.0f, 0.1f)
        .delay (Eighth, 0.2f, 0.0f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (250.0f, 6000.0f, 25.0f)
        .stereo (0.9f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "WHINE").mod (M::Macro2, level (A), 0.15f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "experimental", "lo-fi", "noisy", "vintage", "eerie", "wavetable", "mod-wheel" });

    b.add ("Texture", "Server Room", "A server room's steady roar: fans' air and their low blade hum beating slowly against each other, a disk's high whir and the odd seek tick over it. Hold it as a cold, steady bed; the key sets the fans' hum, and the mod wheel spins them up. M1 tone, M2 whir, M3 echo, M4 space.")
        .wave (A, "Triangle", 0.0f, 0.55f).unison (A, 2, 0.04f, 0.5f, 0.6f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .wave (C, "Sine", 0.0f, 0.18f).tune (C, 2, 0, 7.0f)
        .noise (NoiseType::Pink, 0.55f, -0.2f, false, 0.7f).set (pid::NoiseFilterBal, 0.7f)
        .filter (0, FT::LP24, 1400.0f, 0.15f, 0.0f, 0.4f)
        .filter (1, FT::LP12, 4000.0f, 0.05f)
        .parallel()
        .lfoHz (0, LfoShape::sine(), 0.13f).lfoPhase (0, 0.25f).mod (M::Lfo1, cut (0), oct (0.35f)).mod (M::Lfo1, level (A), 0.1f)
                .mod (M::ModWheel, pitch (A), st (3.0f)).mod (M::ModWheel, pitch (B), st (3.0f)).mod (M::ModWheel, cut (0), oct (0.5f))
        .env (0, 0.01f, 0.0f, 1.0f, 0.35f)
        .lofi (24000.0f, 14.0f, 0.1f, 0.15f, 0.6f, 0.5f)
        .tape (0.05f, 0.05f, 0.25f, 0.0f, 0.2f)
        .chorus (0.3f, 0.2f, 0.4f, 12.0f, 0.1f)
        .delay (Eighth, 0.2f, 0.0f)
        .reverb (0.08f, 1.2f, 0.5f, 0.6f).reverbTone (250.0f, 6000.0f, 25.0f)
        .stereo (1.0f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "WHIR").mod (M::Macro2, level (C), 0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "industrial", "ambient", "noisy", "dark", "digital", "unison", "wavetable", "mod-wheel" });

    // =========================================================================================
    // Lead
    // =========================================================================================
    b.add ("Lead", "Whale Call", "A whale's call as a lead: a sine and a soft triangle through a dark 'oo' that opens as it sounds, over a sub an octave down, every note gliding slowly from the last. Play slow lines low on the keyboard and let the glide do the work; with MPE, slide opens the vowel and pressure brightens it, and the mod wheel adds a slow vibrato. M1 tone, M2 vowel, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.8f)
        .wave (B, "Triangle", 0.0f, 0.55f).tune (B, 0, 0, 4.0f)
        .wave (C, "Sine", 0.0f, 0.6f).tune (C, -1).direct (C)
        .filter (0, FT::Formant, 650.0f, 0.55f, 0.15f, 0.6f).morph (0, 1.0f).f (0, FltP::Mix, 0.6f)
        .env (1, 0.0f, 0.45f, 0.0f, 0.2f).mod (M::Env2, pitch (A), -st (2.0f)).mod (M::Env2, pitch (B), -st (2.0f)).mod (M::Env2, pitch (C), -st (2.0f))
        .env (2, 0.5f, 0.6f, 0.6f, 0.4f).mod (M::Env3, morphOf (0), -0.35f)
        .mono (0.55f, false, false)
        .set (pid::MpeOn, 1.0f)
        .mod (M::Slide, morphOf (0), -0.3f).mod (M::Aftertouch, cut (0), oct (0.5f))
        .mod (M::Velocity, cut (0), oct (0.4f))
        .env (0, 0.012f, 0.0f, 1.0f, 0.4f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.25f)
        .chorus (0.2f, 0.25f, 0.4f, 12.0f, 0.1f)
        .delay (QuarterD, 0.25f, 0.0f)
        .reverb (0.1f, 1.2f, 0.6f, 0.6f).reverbTone (200.0f, 6000.0f, 40.0f)
        .stereo (1.0f, 200.0f)
        .drift (0)
        .wheelVibrato (25.0f, 3.5f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "VOWEL").mod (M::Macro2, morphOf (0), -0.4f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "ambient", "cinematic", "deep", "smooth", "organic", "wavetable", "glide", "mono", "mpe", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Lead", "Wolf Howl", "A wolf's howl as a lead: a voice through a formant 'oo' that slides up into each note, opens as it rises and falls away when you let go, with breath in it and a sine an octave down. Play long notes and leave space; a slow vibrato arrives by itself, hard notes howl brighter and the mod wheel adds more vibrato. M1 tone, M2 vowel, M3 echo, M4 space.")
        .wave (A, "Saw", 0.0f, 0.6f)
        .wave (B, "Pulse Width", 0.3f, 0.45f).tune (B, 0, 0, -5.0f)
        .wave (C, "Sine", 0.0f, 0.55f).tune (C, -1).direct (C)
        .noise (NoiseType::Pink, 0.12f, 0.0f, false, 0.4f)
        .filter (0, FT::Formant, 900.0f, 0.5f, 0.15f, 0.7f).morph (0, 1.0f)
        .env (1, 0.3f, 0.0f, 1.0f, 0.45f).envShape (1, -0.3f, 0.0f, 0.2f)
        .tune (A, 0, -5).tune (B, 0, -5, -5.0f).tune (C, -1, -5)
        .mod (M::Env2, pitch (A), st (5.0f)).mod (M::Env2, pitch (B), st (5.0f)).mod (M::Env2, pitch (C), st (5.0f))
        .mod (M::Env2, morphOf (0), -0.3f)
        .mono (0.08f, true, true)
        .mod (M::Velocity, cut (0), oct (0.5f))
        .env (0, 0.01f, 0.0f, 1.0f, 0.45f)
        .dist (DistType::Tube, 0.2f, 0.35f)
        .tape (0.05f, 0.05f, 0.3f, 0.0f, 0.25f)
        .delay (QuarterD, 0.25f, 0.0f)
        .reverb (0.1f, 1.2f, 0.6f, 0.6f).reverbTone (200.0f, 7000.0f, 40.0f)
        .stereo (0.9f, 200.0f)
        .drift (1)
        .autoVibrato (18.0f, 5.0f, 0.35f, 0.5f)
        .wheelVibrato (25.0f, 5.5f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (0.8f))
        .macro (1, "VOWEL").mod (M::Macro2, morphOf (0), -0.22f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "cinematic", "ambient", "eerie", "organic", "wavetable", "glide", "mono", "velocity", "mod-wheel" });

    b.add ("Lead", "Engine Drone", "An engine you can play: the Engine sample's firing pulses and exhaust, a saw chopped by them for the crank's growl and a sub under both. The key is the gear and the mod wheel the throttle, revving it up; each note blips and settles, and notes played legato slide like a gear change. M1 tone, M2 grit, M3 tail, M4 space.")
        .sample (A, "Engine", 0.8f).tune (A, -1)
        .wave (B, "Saw", 0.0f, 0.5f).tune (B, -2)
        .xmod (B, XmodMode::AM, XmodSrc::OscA, 0.7f)
        .wave (C, "Sine", 0.0f, 0.55f).tune (C, -2).direct (C)
        .noise (NoiseType::Brown, 0.2f, 0.0f, false, 0.3f)
        .env (1, 0.0f, 0.5f, 0.0f, 0.2f).envShape (1, 0.0f, 0.3f, 0.0f)
        .mod (M::Env2, pitch (A), st (3.0f)).mod (M::Env2, pitch (B), st (3.0f)).mod (M::Env2, pitch (C), st (3.0f))
        .mod (M::ModWheel, pitch (A), st (10.0f)).mod (M::ModWheel, pitch (B), st (10.0f)).mod (M::ModWheel, pitch (C), st (10.0f))
        .mod (M::ModWheel, cut (0), oct (1.0f)).mod (M::ModWheel, pid::NoiseLevel, 0.2f)
        .mod (M::Aftertouch, pitch (A), st (3.0f)).mod (M::Aftertouch, pitch (B), st (3.0f))
        .mod (M::Velocity, pid::DistDrive, 0.2f)
        .filter (0, FT::LadderLP24, 1400.0f, 0.2f, 0.2f, 0.4f)
        .mono (0.2f, true, true)
        .bend (7)
        .env (0, 0.008f, 0.0f, 1.0f, 0.35f)
        .dist (DistType::Tube, 0.4f, 0.55f)
        .tape (0.0f, 0.05f, 0.3f, 0.0f, 0.2f)
        .reverb (0.06f, 1.0f, 0.4f, 0.6f).reverbTone (250.0f, 6000.0f, 25.0f)
        .stereo (0.8f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.2f))
        .macro (1, "GRIT").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, xmodOf (B), 0.2f)
        .macro (2, "TAIL").mod (M::Macro3, envP (0, EnvP::Release), 0.1f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "industrial", "cinematic", "gritty", "deep", "sample", "glide", "mono", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Sequence: rhythm, scattered pitch and fixed tones, no tune
    // =========================================================================================
    b.add ("Sequence", "Geiger Clicks", "A Geiger counter's clicks as a rhythm: sharp ticks at random intervals, each with a short, woody knock under it, their density following the mod wheel from a sparse count to a storm. Hold a note under a beat as restless ear candy; hard notes click harder. M1 tone, M2 density, M3 echo, M4 space.")
        .wave (A, "Triangle", 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -1).direct (B)
        .noise (NoiseType::White, 0.0f, 0.0f, false, 0.4f)
        .lfoHz (0, tick(), 9.0f).modUni (M::Lfo1, level (A), 0.7f).modUni (M::Lfo1, level (B), 0.7f).modUni (M::Lfo1, pid::NoiseLevel, 0.7f)
        .lfoHz (1, LfoShape::square(), 5.0f).lfoRandom (1, false).mod (M::Lfo2, lfoRate (0), rateX2 * 2.5f)
        .mod (M::Random, lfoRate (1), rateX2)
        .mod (M::ModWheel, lfoRate (0), rateX2 * 2.5f).mod (M::ModWheel, lfoRate (1), rateX2 * 2.0f)
        .mod (M::Velocity, pid::NoiseLevel, 0.25f)
        .env (1, 0.0f, 0.06f, 0.0f, 0.05f).mod (M::Env2, level (B), 0.25f)
        .filter (0, FT::BP12, 1400.0f, 0.25f, 0.1f, 0.2f)
        .env (0, 0.001f, 0.0f, 1.0f, 0.15f)
        .dist (DistType::SoftClip, 0.5f, 0.6f)
        .comp (-26.0f, 6.0f, 8.0f, 0.5f, 60.0f)
        .tape (0.0f, 0.0f, 0.25f, 0.0f, 0.15f)
        .delay (Sixteenth, 0.2f, 0.0f)
        .reverb (0.06f, 0.8f, 0.3f, 0.5f).reverbTone (250.0f, 7000.0f, 20.0f)
        .stereo (0.8f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "DENSITY").mod (M::Macro2, lfoRate (0), rateX2 * 1.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "experimental", "hip-hop", "percussive", "rhythmic", "glitchy", "wavetable", "velocity", "mod-wheel" });

    b.add ("Sequence", "Dial Tones", "Telephone dial tones as a rhythm: pairs of fixed tones, a row and a column of the keypad, stepped by two sequences of different lengths so the pairs never settle, each with a soft knock on the root under it. Hold a note as a pattern over a beat; the key moves the whole pad, and hard notes sound brighter. M1 tone, M2 line, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 0.6f).tune (A, 2, 5)
        .wave (B, "Sine", 0.0f, 0.6f).tune (B, 3, 2, 52.0f)
        .wave (C, "Triangle", 0.0f, 0.55f).direct (C)
        .seq (0, { 0.0f, 0.332f, 0.668f, 1.0f, 0.332f, 0.0f, 0.668f }, Eighth)
        .mod (M::Seq1, pitch (A), st (5.197f))
        .seq (1, { 0.0f, 0.4985f, 1.0f, 0.4985f, 1.0f }, Eighth)
        .mod (M::Seq2, pitch (B), st (3.468f))
        .amp (0.0f)
        .lfo (0, LfoShape::square(), Eighth).modUni (M::Lfo1, pid::AmpLevel, 1.0f)
        .mod (M::Velocity, cut (0), oct (0.6f))
        .filter (0, FT::LP12, 3400.0f, 0.1f)
        .filter (1, FT::HP12, 300.0f, 0.1f)
        .env (0, 0.002f, 0.0f, 1.0f, 0.12f)
        .dist (DistType::Tube, 0.25f, 0.4f)
        .tape (0.0f, 0.05f, 0.25f, 0.0f, 0.2f)
        .delay (Sixteenth, 0.2f, 0.0f)
        .reverb (0.06f, 0.9f, 0.3f, 0.5f).reverbTone (250.0f, 7000.0f, 20.0f)
        .stereo (0.8f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "LINE").mod (M::Macro2, pid::DistDrive, 0.3f).mod (M::Macro2, level (C), -0.2f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "hip-hop", "experimental", "digital", "rhythmic", "sequencer", "wavetable", "velocity" });

    b.add ("Sequence", "Dot Matrix", "A dot-matrix printer's head as a rhythm: short bursts of buzzing noise in an uneven eleven-step pattern, their pitch scattered at random on every step, with a carriage thunk once a bar. Hold a note over a beat; the key tunes the buzz, and hard notes hit harder. M1 tone, M2 scatter, M3 echo, M4 space.")
        .wave (A, "Digital Chaos", 0.4f, 0.65f).tune (A, 1)
        .wave (B, "Square", 0.0f, 0.4f).tune (B, 1, 0, 9.0f)
        .wave (C, "Sine", 0.0f, 0.0f).tune (C, -1).direct (C)
        .seq (0, { 1.0f, 1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, -1.0f, 1.0f }, ThirtySecond, SeqMode::Trigger)
        .amp (0.0f)
        .lfo (0, burst(), ThirtySecond).modUni (M::Lfo1, pid::AmpLevel, 1.0f, M::Seq1)
        .lfo (1, LfoShape::square(), ThirtySecond).lfoRandom (1, false).mod (M::Lfo2, pitch (A), st (6.0f)).mod (M::Lfo2, cut (0), oct (0.8f))
        .seq (1, { 1.0f, -1.0f, -1.0f, -1.0f }, Quarter, SeqMode::Trigger)
        .lfo (2, LfoShape::pulseDecay(), Quarter).modUni (M::Lfo3, level (C), 0.55f, M::Seq2)
        .modUni (M::Lfo3, pid::AmpLevel, 0.3f, M::Seq2)
        .mod (M::Velocity, level (A), 0.2f)
        .filter (0, FT::BP12, 1800.0f, 0.3f, 0.2f, 0.3f)
        .env (0, 0.001f, 0.0f, 1.0f, 0.12f)
        .dist (DistType::Tube, 0.4f, 0.5f)
        .comp (-24.0f, 5.0f, 6.0f, 0.5f, 60.0f)
        .tape (0.0f, 0.05f, 0.25f, 0.0f, 0.2f)
        .delay (Sixteenth, 0.2f, 0.0f)
        .reverb (0.06f, 0.8f, 0.3f, 0.5f).reverbTone (250.0f, 7000.0f, 20.0f)
        .stereo (0.8f, 200.0f)
        .drift (3)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.0f))
        .macro (1, "SCATTER").mod (M::Macro2, reso (0), 0.3f).mod (M::Macro2, pos (A), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.25f).mod (M::Macro3, pid::DelayFb, 0.15f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.2f).mod (M::Macro4, pid::ReverbDecay, 0.2f)
        .tags ({ "experimental", "hip-hop", "glitchy", "rhythmic", "percussive", "sequencer", "wavetable", "velocity" });

    // =========================================================================================
    // Drums
    // =========================================================================================
    b.add ("Drums", "Confirm Click", "An interface confirm as a hit: a crisp tick, a tiny rising tone and a short, soft knock under both, over in a tenth of a second. Use it as a clean, bright accent or a click on the offbeat; the key tunes the tone, and hard notes tick sharper. M1 tone, M2 tick, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.55f).tune (A, 3)
        .wave (B, "Sine", 0.0f, 0.75f).tune (B, -1, -3).fixedPitch (B).direct (B)
        .wave (C, "Triangle", 0.0f, 0.25f).tune (C, 3).fixedPitch (C)
        .noise (NoiseType::White, 0.0f, 0.3f, false, 0.2f)
        .env (1, 0.0f, 0.006f, 0.0f, 0.005f).modUni (M::Env2, pid::NoiseLevel, 0.6f)
        .env (2, 0.0f, 0.03f, 0.0f, 0.02f).mod (M::Env3, pitch (A), -st (5.0f)).mod (M::Env3, pitch (B), st (10.0f))
        .mod (M::Velocity, pid::NoiseLevel, 0.25f)
        .filter (0, FT::HP12, 180.0f, 0.1f)
        .env (0, 0.0005f, 0.14f, 0.0f, 0.08f).envShape (0, 0.0f, -0.3f, -0.5f)
        .dist (DistType::SoftClip, 0.35f, 0.5f)
        .comp (-22.0f, 5.0f, 6.0f, 0.5f, 60.0f)
        .tape (0.0f, 0.0f, 0.2f, 0.0f, 0.1f)
        .reverb (0.05f, 0.7f, 0.3f, 0.5f).reverbTone (300.0f, 9000.0f, 15.0f)
        .stereo (0.8f, 200.0f)
        .drift (2)
        .macro (0, "TONE").mod (M::Macro1, level (C), 0.25f).mod (M::Macro1, level (B), -0.2f)
        .macro (1, "TICK").mod (M::Macro2, pid::NoiseLevel, 0.25f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.05f).mod (M::Macro3, level (B), -0.08f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.07f).mod (M::Macro4, pid::ReverbDecay, 0.06f).mod (M::Macro4, level (B), 0.1f)
        .tags ({ "game", "hip-hop", "percussive", "short", "clean", "wavetable", "velocity" });
}

} // namespace cnoidal::bank
