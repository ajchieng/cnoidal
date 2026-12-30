// Factory pack "Struck & Bells": bells, chimes and struck plucks. It is written to
// docs/preset-style-guide.md: every sound answers velocity and the mod wheel, about a third answer
// aftertouch (one is MPE). The only sounds built on a sampled instrument say so (the bell, the
// wooden bars, the glass hit, the felt piano); the rest are synthesised and named for what they
// sound like, not for an instrument they are not. It also plays parts of the engine no sound used
// yet: the Clavinet, Harpsichord and Partial Scatter tables (the first two named for how they were
// built, not for what the sounds here are).
//
// The brief, one line per sound:
//   Bells    Rubbed Glass (two glass tones beating, swelling in), Distant Bell (the sampled bell,
//            far away), Ring Bell (ring-modulated sines at an uneven ratio), Prime Chime (prime
//            harmonics only, thinning as it rings), Golden Chime (Fibonacci harmonics, drifting),
//            Metal Sheet (clusters narrowing into ringing points), Mallet Roll (wooden bars rolled
//            while held), Glass Drops (a chirp down onto a small glass ring, skipping echoes),
//            Struck Tube (a click in a comb of odd harmonics), Tiny Bells (high, short, every
//            strike a little different), Humming Ring (three beating partials, MPE), Scatter
//            Chime (a random sparse spectrum per strike), Deep Bell (a low FM bell a tritone
//            apart), Wind Chime (a held key sways a chime of tubes), Singing Bell (the bell opening
//            into a sung aah)
//   Plucks   Nasal Snap (a thin pulse with moving notches), Jangle Pluck (two detuned tones
//            plucked near the end), Hammered Wire (a burst in a tuned comb, doubled), Water Drop
//            (a sine leaping up into the note), Wood Knock (a tuned knock with a click), Buzzing
//            Pluck (a comb sweeping through a folded tone), Shard Pluck (glass hit broken into
//            grains), Tremble Pluck (a fast flutter after the strike), Crest Pluck (cnoidal
//            crests relaxing to a sine), Overtone Pluck (a harmonic comb sweeping up), Tin Pluck
//            (a short, uneven FM clang), Felt Hammer (the felt piano cut short and muffled)
#include "../PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addStruckBells (Bank& b)
{
    b.pack ("Struck & Bells");

    // =========================================================================================
    // Bells
    // =========================================================================================
    b.add ("Bells", "Rubbed Glass", "A wet finger run round the rim of a glass: two glassy tones a few cents apart swell in slowly and beat against each other while the key is held. Hard notes change which partials ring; the mod wheel makes the beating faster; aftertouch presses harder and it swells louder. M1 glass, M2 beat, M3 swell, M4 space.")
        .wave (A, "Glass", 0.15f)
        .wave (B, "Glass", 0.15f, 0.6f).tune (B, 0, 0, 3.0f)
        .wave (C, "Sine", 0.0f, 0.3f).tune (C, 1)
        .mod (M::Velocity, pos (A), 0.25f).mod (M::Velocity, pos (B), 0.25f)
        .mod (M::ModWheel, fine (B), ct (6.0f))
        .modUni (M::Aftertouch, pid::AmpLevel, 0.3f)
        .filter (0, FT::HP12, 220.0f, 0.05f)
        .env (0, 0.5f, 1.5f, 0.75f, 2.0f)
        .reverb (0.35f, 4.5f, 0.8f)
        .macro (0, "GLASS").mod (M::Macro1, pos (A), 0.5f).mod (M::Macro1, pos (B), 0.5f)
        .macro (1, "BEAT").mod (M::Macro2, fine (B), ct (8.0f))
        .macro (2, "SWELL").mod (M::Macro3, envP (0, EnvP::Attack), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "glassy", "soft", "evolving", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bells", "Distant Bell", "The sampled bell heard from across a valley: its top rolled off, its low end thinned, arriving late into a long, wide space with a faint echo. Hard notes bring it a little nearer; the mod wheel carries it further away. M1 distance, M2 echo, M3 length, M4 size.")
        .sample (A, "Bell", 0.9f)
        .filter (0, FT::LP12, 2200.0f, 0.05f, 0.0f, 0.3f)
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::ModWheel, cut (0), -oct (1.2f)).mod (M::ModWheel, pid::ReverbMix, 0.2f)
        .env (0, 0.002f, 5.0f, 0.0f, 3.5f)
        .eq (-4.0f, 0.0f, -3.0f)
        .delay (QuarterD, 0.3f, 0.15f, DelayMode::Wide)
        .reverb (0.5f, 6.0f, 0.9f, 0.6f)
        .reverbTone (150.0f, 6000.0f, 60.0f, 0.4f)
        .macro (0, "DISTANCE").mod (M::Macro1, cut (0), -oct (1.5f)).mod (M::Macro1, pid::ReverbMix, 0.2f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "SIZE").mod (M::Macro4, pid::ReverbSize, 0.3f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "cinematic", "ambient", "dark", "long", "sample", "velocity", "mod-wheel" });

    b.add ("Bells", "Ring Bell", "A bell made by ring-modulating two sines at an uneven ratio, so its partials fall between the harmonics, with a plain sine under it to carry the note. Hard notes ring more of the clang; the mod wheel bends the ratio for a stranger bell. M1 ratio, M2 clang, M3 decay, M4 space.")
        .wave (A, "Sine", 0.0f, 0.7f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 4)
        .xmod (A, XmodMode::RM, XmodSrc::OscB, 0.6f)
        .wave (C, "Sine", 0.0f, 0.45f)
        .env (1, 0.001f, 1.2f, 0.0f, 1.2f).mod (M::Env2, xmodOf (A), 0.3f)
        .mod (M::Velocity, xmodOf (A), 0.2f)
        .mod (M::ModWheel, pitch (B), st (4.0f))
        .env (0, 0.001f, 3.0f, 0.0f, 2.2f).envShape (0, 0.0f, -0.4f, -0.4f)
        .delay (Eighth, 0.3f, 0.12f).reverb (0.32f, 3.5f, 0.75f)
        .macro (0, "RATIO").mod (M::Macro1, pitch (B), st (7.0f))
        .macro (1, "CLANG").mod (M::Macro2, xmodOf (A), 0.3f)
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "experimental", "metallic", "clean", "digital", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Prime Chime", "A chime of the root and its prime-numbered harmonics only, so it rings neither quite hollow nor quite full. It strikes with many primes and thins to a few as it rings. Hard notes strike with more; the mod wheel keeps more of them ringing. M1 primes, M2 bloom, M3 echo, M4 space.")
        .wave (A, "Prime Partials", 0.35f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 1.0f, 0.0f, 1.0f).mod (M::Env2, pos (A), 0.4f)
        .mod (M::Velocity, pos (A), 0.25f)
        .mod (M::ModWheel, pos (A), 0.35f)
        .env (0, 0.001f, 2.4f, 0.0f, 1.8f).envShape (0, 0.0f, -0.35f, -0.4f)
        .chorus (0.15f).delay (EighthD, 0.35f, 0.18f).reverb (0.3f, 3.5f, 0.75f)
        .macro (0, "PRIMES").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "BLOOM").mod (M::Macro2, envP (1, EnvP::Decay), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "pop", "bright", "glassy", "digital", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Golden Chime", "A soft chime built only from Fibonacci harmonics (1, 2, 3, 5, 8, 13 and up), with a second, brighter copy an octave above; the balance between their high and low partials drifts slowly while it rings, so it shimmers. Hard notes are brighter; the mod wheel lets the upper copy drift too. M1 tone, M2 drift speed, M3 length, M4 space.")
        .wave (A, "Fibonacci", 0.25f)
        .wave (B, "Fibonacci", 0.5f, 0.35f).tune (B, 1, 0, 4.0f)
        .lfoHz (0, LfoShape::sine(), 0.35f, LfoMode::Trigger)
        .modBi (M::Lfo1, pos (A), 0.15f)
        .modBi (M::Lfo1, pos (B), 0.35f, M::ModWheel)
        .mod (M::Velocity, pos (A), 0.3f)
        .env (0, 0.003f, 4.0f, 0.0f, 3.0f).envShape (0, 0.0f, -0.3f, -0.4f)
        .chorus (0.25f, 0.4f, 0.4f).reverb (0.38f, 4.5f, 0.8f)
        .macro (0, "TONE").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "DRIFT").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "soft", "glassy", "evolving", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Metal Sheet", "A large metal sheet struck and left to shiver: wide clusters of high partials narrow over a couple of seconds into a few ringing points, with a hiss of strike and a slow flanger. Hard notes strike it harder; the mod wheel shakes the clusters; aftertouch wobbles the whole sheet. M1 ring, M2 strike, M3 flange, M4 space.")
        .wave (A, "Metal Cluster", 0.8f).tune (A, -1)
        .env (1, 0.001f, 2.5f, 0.0f, 2.0f).mod (M::Env2, pos (A), -0.8f)
        .noise (NoiseType::White, 0.0f, 0.3f)
        .env (2, 0.0f, 0.08f, 0.0f, 0.08f).modUni (M::Env3, pid::NoiseLevel, 0.4f)
        .mod (M::Velocity, pid::NoiseLevel, 0.2f)
        .lfoHz (0, LfoShape::sine(), 6.0f, LfoMode::Free).lfoRandom (0, true)
        .modBi (M::Lfo1, pos (A), 0.15f, M::ModWheel)
        .mod (M::Lfo1, fine (A), ct (30.0f), M::Aftertouch)
        .filter (0, FT::HP12, 150.0f, 0.05f)
        .env (0, 0.001f, 4.0f, 0.0f, 3.0f)
        .flanger (0.35f, 0.1f, 0.6f, 0.4f, 0.6f)
        .reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "RING").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "STRIKE").mod (M::Macro2, pid::NoiseLevel, 0.3f)
        .macro (2, "FLANGE").mod (M::Macro3, pid::FlangerMix, 0.4f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "cinematic", "metallic", "dark", "evolving", "noisy", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bells", "Mallet Roll", "Wooden bars rolled with two mallets while the key is held: the sampled wooden bar strikes first, then a mallet tone repeats under it in a fast roll. Hard notes open the tone; the mod wheel rolls faster; aftertouch rolls louder. M1 roll, M2 speed, M3 wood, M4 room.")
        .sample (A, "Marimba", 0.6f)
        .wave (B, "Mallet Decay", 0.3f, 0.2f)
        .lfoHz (0, LfoShape::pulseDecay(), 13.0f, LfoMode::Trigger)
        .modUni (M::Lfo1, level (B), 0.5f, M::Macro1)
        .mod (M::ModWheel, lfoRate (0), rateX2)
        .mod (M::Aftertouch, level (B), 0.3f)
        .filter (0, FT::LP12, 3500.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 1.2f, 0.6f, 0.4f)
        .reverb (0.22f, 1.8f)
        .macro (0, "ROLL", 0.8f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "WOOD").mod (M::Macro3, pos (B), 0.4f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "organic", "warm", "percussive", "rhythmic", "sample", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bells", "Glass Drops", "Drops of glass: each note falls into place from a little above, a quick chirp down onto a small glassy ring with the sampled glass hit under it, skipping across the stereo field in sixteenth echoes. Hard notes fall further and hit harder; the mod wheel adds more echoes. M1 fall, M2 echo, M3 ring, M4 space.")
        .wave (A, "Glass", 0.6f).tune (A, 1)
        .sample (B, "Glass Hit", 0.35f)
        .env (2, 0.0f, 0.035f, 0.0f, 0.03f).mod (M::Env3, pitch (A), st (7.0f), M::Velocity)
        .mod (M::Velocity, level (B), 0.3f)
        .modBi (M::Random, pid::VoicePan, 0.6f)
        .mod (M::ModWheel, pid::DelayFb, 0.3f)
        .env (0, 0.001f, 0.9f, 0.0f, 0.8f)
        .delay (Sixteenth, 0.4f, 0.25f).delayTone (300.0f, 7000.0f)
        .reverb (0.3f, 3.0f, 0.7f)
        .macro (0, "FALL").mod (M::Macro1, envP (2, EnvP::Decay), 0.2f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "RING").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "pop", "glassy", "bright", "wide", "wavetable", "sample", "velocity", "mod-wheel" });

    b.add ("Bells", "Struck Tube", "A metal tube struck with a hard mallet: a short click rings in a tuned comb that keeps only the odd harmonics, so it sounds hollow, with a soft sine beside it for the note. Hard notes strike brighter; the mod wheel damps the tube. M1 damp, M2 mallet, M3 body, M4 room.")
        .wave (A, "Sine", 0.0f, 0.25f).direct (A)
        .noise (NoiseType::White, 0.0f, 0.2f, false, 0.0f)                          // one burst for both sides
        .env (1, 0.0f, 0.01f, 0.0f, 0.01f).envShape (1, 0.0f, 0.0f, 0.0f).modUni (M::Env2, pid::NoiseLevel, 1.0f)
        .filter (0, FT::CombMinus, 523.25f, 0.993f, 0.0f, 1.0f).morph (0, 0.08f)     // negative feedback: sounds an octave below the cutoff
        .filter (1, FT::LP12, 7000.0f, 0.05f, 0.1f, 0.5f).gain (1, 12.0f)
        .mod (M::Velocity, pid::NoiseColor, 0.4f)
        .mod (M::ModWheel, morphOf (0), 0.4f)
        .env (0, 0.0005f, 5.0f, 0.0f, 1.0f).envShape (0, 0.0f, -0.2f, -0.45f)
        .voices (10)
        .reverb (0.25f, 2.5f, 0.7f)
        .macro (0, "DAMP").mod (M::Macro1, morphOf (0), 0.5f)
        .macro (1, "MALLET").mod (M::Macro2, pid::NoiseColor, -0.7f)
        .macro (2, "BODY").mod (M::Macro3, level (A), 0.3f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "metallic", "hollow", "percussive", "organic", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Tiny Bells", "A handful of tiny bells, high and short: a bright FM wave an octave up with a sine above it, each strike landing a little differently, with a quick echo. Hard notes ring brighter; the mod wheel lets them ring longer. M1 shine, M2 length, M3 echo, M4 space.")
        .wave (A, "FM 7-1", 0.3f).tune (A, 1)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 2)
        .modBi (M::Random, pos (A), 0.15f).modBi (M::Random, fine (A), ct (6.0f))
        .mod (M::Velocity, pos (A), 0.3f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .filter (0, FT::HP12, 400.0f, 0.05f)
        .env (0, 0.001f, 0.55f, 0.0f, 0.5f).envShape (0, 0.0f, -0.4f, -0.4f)
        .delay (Sixteenth, 0.35f, 0.2f).reverb (0.3f, 3.0f, 0.8f)
        .macro (0, "SHINE").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "pop", "bright", "glassy", "short", "metallic", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Humming Ring", "A struck metal ring that keeps humming: three sine partials at uneven ratios, the lower two doubled a few cents apart so it beats slowly as it rings. MPE: pressing keeps it humming louder and sliding up the key brings out the top partial. On an ordinary keyboard aftertouch does the pressing and the mod wheel brings out the top partial. Hard notes strike brighter. M1 beat, M2 partials, M3 decay, M4 space.")
        .wave (A, "Sine", 0.0f, 0.6f).unison (A, 2, 0.02f, 0.7f, 0.5f)
        .wave (B, "Sine", 0.0f, 0.3f).tune (B, 1, 5, 26.0f).unison (B, 2, 0.03f, 0.7f, 0.6f)
        .wave (C, "Sine", 0.0f, 0.15f).tune (C, 2, 4, 38.0f)
        .set (pid::MpeOn, 1.0f)
        .mod (M::Velocity, level (C), 0.25f)
        .mod (M::Slide, level (C), 0.3f)
        .mod (M::ModWheel, level (C), 0.3f)
        .modUni (M::Aftertouch, pid::AmpLevel, 0.25f)
        .env (0, 0.002f, 4.0f, 0.35f, 3.0f).envShape (0, 0.0f, -0.3f, -0.4f)
        .reverb (0.32f, 4.0f, 0.8f)
        .macro (0, "BEAT").mod (M::Macro1, detuneOf (A), 0.2f).mod (M::Macro1, detuneOf (B), 0.2f)
        .macro (1, "PARTIALS").mod (M::Macro2, level (B), 0.3f).mod (M::Macro2, level (C), 0.2f)
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.2f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "metallic", "evolving", "long", "unison", "wavetable", "mpe", "aftertouch", "mod-wheel", "velocity" });

    b.add ("Bells", "Scatter Chime", "A chime whose partials are scattered at random: each strike reads one of several sparse spectra, chosen anew for every note, and glides toward the next as it rings, so no two notes ring alike. Hard notes ring brighter; the mod wheel moves it to another set of partials. M1 scatter, M2 partials, M3 tone, M4 space.")
        .wave (A, "Partial Scatter", 0.2f).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.3f)
        .modBi (M::Random, pos (A), 0.3f, M::Macro1)
        .env (1, 2.0f, 1.0f, 1.0f, 1.0f).mod (M::Env2, pos (A), 0.25f)
        .mod (M::ModWheel, pos (A), 0.3f)
        .filter (0, FT::LP12, 5000.0f, 0.05f, 0.0f, 0.4f)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.001f, 3.0f, 0.0f, 2.2f).envShape (0, 0.0f, -0.35f, -0.4f)
        .delay (QuarterT, 0.3f, 0.15f).reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "SCATTER", 0.8f)
        .macro (1, "PARTIALS").mod (M::Macro2, pos (A), 0.4f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "experimental", "glassy", "metallic", "evolving", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Deep Bell", "A deep, slow FM bell an octave down: two sines a tritone apart, so it booms with an uneven, dark clang, into a long tail. Hard notes clang harder; the mod wheel and aftertouch bring the clang back in as it rings. M1 clang, M2 weight, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.85f).tune (A, -1).phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, -1, 6, -5.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.08f)
        .env (1, 0.001f, 2.5f, 0.0f, 2.5f).mod (M::Env2, xmodOf (A), 0.3f)
        .mod (M::Velocity, xmodOf (A), 0.12f)
        .mod (M::ModWheel, xmodOf (A), 0.2f)
        .mod (M::Aftertouch, xmodOf (A), 0.2f)
        .env (0, 0.001f, 6.0f, 0.0f, 4.0f).envShape (0, 0.0f, -0.3f, -0.4f)
        .eq (2.0f, 0.0f, -2.0f)
        .reverb (0.4f, 5.5f, 0.85f)
        .macro (0, "CLANG").mod (M::Macro1, xmodOf (A), 0.25f)
        .macro (1, "WEIGHT").mod (M::Macro2, pid::EqLowGain, 0.2f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "cinematic", "dark", "deep", "metallic", "fm", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Bells", "Wind Chime", "Hold a key and a chime sways in the wind: thin tubes tuned to a minor seventh chord around the note strike one at a time, in random order, some harder and brighter than others. Hard notes strike brighter; the mod wheel uses harder tubes. M1 gusts, M2 echo, M3 ring, M4 space.")
        .wave (A, "Bell Tones", 0.4f, 1.0f).tune (A, 1)
        .wave (B, "Sine", 0.0f, 0.45f).tune (B, 2)
        .seq (0, { 0.0f, 3.0f / 12.0f, 7.0f / 12.0f, 10.0f / 12.0f, 1.0f, -2.0f / 12.0f, -5.0f / 12.0f, 7.0f / 12.0f }, Eighth, SeqMode::Trigger)
        .seqOrder (0, SeqDir::Random)
        .modBi (M::Seq1, pitch (A), st (12.0f)).modBi (M::Seq1, pitch (B), st (12.0f))
        .seq (1, { 1.0f, -0.4f, 0.5f, -1.0f, 0.8f, -0.2f, 0.1f, -0.7f }, Eighth, SeqMode::Trigger)
        .seqOrder (1, SeqDir::Random)
        .filter (0, FT::LP12, 4000.0f, 0.1f, 0.0f, 0.4f)
        .modBi (M::Seq2, cut (0), oct (1.5f), M::Macro1)
        .mod (M::Velocity, cut (0), oct (1.0f))
        .mod (M::ModWheel, pos (A), 0.4f)
        .lfo (0, LfoShape::pulseDecay(), Eighth, LfoMode::Trigger)
        .amp (0.05f).modUni (M::Lfo1, pid::AmpLevel, 0.95f)
        .env (0, 0.001f, 1.0f, 1.0f, 1.2f)
        .delay (QuarterD, 0.35f, 0.2f).reverb (0.4f, 4.0f, 0.8f)
        .macro (0, "GUSTS", 0.7f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "RING").mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "ambient", "metallic", "airy", "rhythmic", "sequencer", "wavetable", "velocity", "mod-wheel" });

    b.add ("Bells", "Singing Bell", "A struck bell whose ring opens into a sung aah: the sampled bell strikes, and the aah choir fades in under it at the same pitch and holds while the key does. Hard notes strike the bell harder; the mod wheel brings the voices forward; aftertouch swells them. M1 voices, M2 bell, M3 swell, M4 space.")
        .sample (A, "Bell", 0.7f)
        .sample (B, "Choir Aah", 0.2f)
        .env (1, 0.5f, 0.5f, 1.0f, 1.5f).mod (M::Env2, level (B), 0.4f)
        .mod (M::ModWheel, level (B), 0.3f)
        .mod (M::Aftertouch, level (B), 0.3f)
        .mod (M::Velocity, level (A), 0.3f)
        .filter (0, FT::LP12, 6000.0f, 0.05f, 0.0f, 0.3f)
        .env (0, 0.001f, 3.0f, 0.6f, 2.5f)
        .chorus (0.2f).reverb (0.4f, 5.0f, 0.85f)
        .macro (0, "VOICES").mod (M::Macro1, level (B), 0.3f)
        .macro (1, "BELL").mod (M::Macro2, level (A), 0.3f)
        .macro (2, "SWELL").mod (M::Macro3, envP (1, EnvP::Attack), 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "cinematic", "ambient", "lush", "soft", "sample", "velocity", "mod-wheel", "aftertouch" });

    // =========================================================================================
    // Plucks
    // =========================================================================================
    b.add ("Pluck", "Nasal Snap", "A thin, nasal, snapping pluck for funky parts: a narrow pulse with notches moving through its harmonics, cut off quickly by a resonant filter. Hard notes snap brighter; aftertouch opens a wah on held notes; the mod wheel moves the notches for a rounder, hollower tone. M1 notches, M2 wah, M3 length, M4 room.")
        .wave (A, "Clavinet", 0.2f).phase (A, 0.0f, 0.0f)
        .mod (M::Velocity, pos (A), -0.2f)
        .mod (M::ModWheel, pos (A), 0.5f)
        .filter (0, FT::LP12, 2500.0f, 0.35f, 0.0f, 0.5f)
        .env (1, 0.0f, 0.25f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (0.8f))
        .mod (M::Aftertouch, cut (0), oct (1.5f))
        .env (0, 0.001f, 0.35f, 0.15f, 0.12f)
        .dist (DistType::Tube, 0.2f, 0.5f)
        .reverb (0.12f, 1.0f, 0.4f)
        .macro (0, "NOTCHES").mod (M::Macro1, pos (A), 0.5f)
        .macro (1, "WAH").mod (M::Macro2, cut (0), oct (2.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f).mod (M::Macro3, envP (0, EnvP::Sustain), 0.3f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "house", "pop", "plucky", "thin", "punchy", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pluck", "Jangle Pluck", "A bright, jangling pluck: two slightly detuned copies of a tone plucked near its end, so the harmonics at the pluck point drop out, with a quieter copy an octave up. Hard notes pluck nearer the end for more jangle; the mod wheel plucks further in, rounder and darker. M1 pluck point, M2 jangle, M3 length, M4 room.")
        .wave (A, "Harpsichord", 0.15f).unison (A, 2, 0.06f, 0.6f, 0.7f)
        .wave (B, "Harpsichord", 0.3f, 0.3f).tune (B, 1)
        .filter (0, FT::LP12, 5500.0f, 0.05f, 0.0f, 0.4f)
        .mod (M::Velocity, pos (A), -0.15f)
        .mod (M::ModWheel, pos (A), 0.6f)
        .env (0, 0.001f, 1.4f, 0.0f, 0.35f).envShape (0, 0.0f, -0.35f, -0.4f)
        .reverb (0.2f, 1.6f, 0.5f)
        .macro (0, "POINT").mod (M::Macro1, pos (A), 0.5f).mod (M::Macro1, pos (B), 0.5f)
        .macro (1, "JANGLE").mod (M::Macro2, detuneOf (A), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "pop", "bright", "vintage", "plucky", "unison", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Hammered Wire", "A taut wire struck with a small hammer: a bright burst ringing in a tuned comb, with a soft tone a few cents sharp beside it so it shimmers like a pair of wires. Hard notes strike brighter; the mod wheel lets it ring longer. M1 damp, M2 hammer, M3 pair, M4 room.")
        .wave (A, "Pluck Decay", 0.3f, 0.2f).tune (A, 0, 0, 7.0f).direct (A)
        .noise (NoiseType::Blue, 0.0f, 0.2f, false, 0.0f)                           // one burst for both sides
        .env (1, 0.0f, 0.006f, 0.0f, 0.006f).envShape (1, 0.0f, 0.0f, 0.0f).modUni (M::Env2, pid::NoiseLevel, 1.0f)
        .filter (0, FT::CombPlus, 261.63f, 0.985f, 0.0f, 1.0f).morph (0, 0.05f)
        .filter (1, FT::HP12, 120.0f, 0.05f).gain (1, 12.0f)                       // a short burst barely fills the comb
        .mod (M::Velocity, pid::NoiseColor, 0.4f)
        .mod (M::ModWheel, reso (0), 0.012f)
        .env (0, 0.0005f, 4.0f, 0.0f, 0.6f).envShape (0, 0.0f, -0.25f, -0.45f)
        .voices (10)
        .reverb (0.2f, 1.8f, 0.6f)
        .macro (0, "DAMP").mod (M::Macro1, morphOf (0), 0.5f)
        .macro (1, "HAMMER").mod (M::Macro2, pid::NoiseColor, -0.7f)
        .macro (2, "PAIR").mod (M::Macro3, level (A), 0.3f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "metallic", "bright", "organic", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Water Drop", "A drop of water: a round sine that leaps up an octave into the note in a few hundredths of a second, each drop tuned a hair differently, with a soft echo. Hard notes are brighter; the mod wheel adds more echoes. M1 bloop, M2 echo, M3 length, M4 space.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f)
        .wave (B, "Triangle", 0.0f, 0.15f).tune (B, 1)
        .env (2, 0.0f, 0.04f, 0.0f, 0.04f)
        .mod (M::Env3, pitch (A), -st (12.0f)).mod (M::Env3, pitch (B), -st (12.0f))
        .modBi (M::Random, fine (A), ct (15.0f)).modBi (M::Random, fine (B), ct (15.0f))
        .mod (M::Velocity, level (B), 0.2f)
        .mod (M::ModWheel, pid::DelayFb, 0.3f)
        .env (0, 0.001f, 0.35f, 0.0f, 0.3f).envShape (0, 0.0f, -0.4f, -0.4f)
        .delay (EighthD, 0.35f, 0.2f).reverb (0.3f, 2.5f, 0.7f)
        .macro (0, "BLOOP").mod (M::Macro1, envP (2, EnvP::Decay), 0.15f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "downtempo", "soft", "organic", "clean", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Wood Knock", "A tuned knock on a hollow block of wood: two sines at an uneven ratio that drop quickly onto the note, a short click of filtered noise at the strike, and almost no ring. Hard notes knock harder and brighter; the mod wheel lets the block ring a little. M1 ring, M2 click, M3 drop, M4 room.")
        .wave (A, "Sine", 0.0f, 0.9f).phase (A, 0.0f, 0.0f).direct (A)
        .wave (B, "Sine", 0.0f, 0.25f).tune (B, 1, 5).direct (B)
        .env (2, 0.0f, 0.02f, 0.0f, 0.02f).mod (M::Env3, pitch (A), st (5.0f)).mod (M::Env3, pitch (B), st (5.0f))
        .noise (NoiseType::White, 0.0f, 0.3f, false, 0.0f)
        .env (1, 0.0f, 0.008f, 0.0f, 0.008f).modUni (M::Env2, pid::NoiseLevel, 0.5f)
        .filter (0, FT::BP12, 1500.0f, 0.3f, 0.0f, 0.8f)
        .mod (M::Velocity, pid::NoiseLevel, 0.2f).mod (M::Velocity, level (B), 0.2f)
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.15f)
        .env (0, 0.0005f, 0.14f, 0.0f, 0.1f).envShape (0, 0.0f, -0.3f, -0.3f)
        .reverb (0.15f, 1.0f, 0.4f)
        .macro (0, "RING").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "CLICK").mod (M::Macro2, pid::NoiseLevel, 0.3f)
        .macro (2, "DROP").mod (M::Macro3, envP (2, EnvP::Decay), 0.1f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "percussive", "organic", "short", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Buzzing Pluck", "A pluck that buzzes as it rings: a comb of notches sweeps through the tone as it dies, so it shimmers and whines, and the wave is folded back on itself a little for a hard edge. Hard notes buzz more; the mod wheel moves the comb; aftertouch adds more buzz to held notes. M1 buzz, M2 sweep, M3 length, M4 room.")
        .wave (A, "Comb Sweep", 0.1f).warp (A, WarpMode::Mirror, 0.15f)
        .env (1, 0.0f, 0.9f, 0.0f, 0.5f).mod (M::Env2, pos (A), 0.5f)
        .mod (M::Velocity, warpOf (A), 0.25f)
        .mod (M::ModWheel, pos (A), 0.35f)
        .mod (M::Aftertouch, warpOf (A), 0.3f)
        .filter (0, FT::LP12, 4500.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.001f, 1.2f, 0.1f, 0.4f)
        .reverb (0.18f, 1.5f)
        .macro (0, "BUZZ").mod (M::Macro1, warpOf (A), 0.3f)
        .macro (1, "SWEEP").mod (M::Macro2, envP (1, EnvP::Decay), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "experimental", "gritty", "plucky", "warp", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pluck", "Shard Pluck", "Shards of glass: the sampled glass hit broken into short grains that scatter a little in pitch and across the stereo field, over a soft glassy tone. Hard notes throw out more grains; the mod wheel scatters them wider in pitch. M1 scatter, M2 grain size, M3 length, M4 space.")
        .grain (A, "Glass Hit", 0.05f, 0.04f, 35.0f, 1.0f).cloud (A, 0.4f, 0.05f, 0.0f, 0.9f)
        .wave (B, "Glass", 0.3f, 0.45f)
        .mod (M::Velocity, oscParam (A, OscP::GrnDensity), 0.25f)
        .mod (M::ModWheel, oscParam (A, OscP::GrnPitchRand), 0.3f)
        .env (0, 0.001f, 0.8f, 0.0f, 0.6f)
        .reverb (0.3f, 2.5f, 0.7f)
        .macro (0, "SCATTER").mod (M::Macro1, oscParam (A, OscP::GrnSpray), 0.4f)
        .macro (1, "GRAIN").mod (M::Macro2, oscParam (A, OscP::GrnSize), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.35f).mod (M::Macro4, pid::ReverbDecay, 0.15f)
        .tags ({ "experimental", "glassy", "glitchy", "wide", "granular", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Tremble Pluck", "A soft pluck that trembles as it rings: a round tone between a triangle and a saw, with a triangle an octave up, whose loudness flutters quickly, fading in just after the strike. Hard notes open the filter; the mod wheel deepens the tremble; aftertouch speeds it up. M1 depth, M2 speed, M3 tone, M4 echo.")
        .wave (A, "Tri to Saw", 0.4f)
        .wave (B, "Triangle", 0.0f, 0.3f).tune (B, 1)
        .lfoHz (0, LfoShape::sine(), 10.0f, LfoMode::Trigger).lfoFade (0, 0.06f, 0.2f)
        .modUni (M::Lfo1, pid::AmpLevel, -0.6f, M::Macro1)
        .modUni (M::Lfo1, level (A), -0.5f, M::ModWheel)
        .mod (M::Aftertouch, lfoRate (0), rateX2)
        .filter (0, FT::LP12, 1800.0f, 0.15f, 0.0f, 0.4f)
        .env (1, 0.0f, 0.3f, 0.0f, 0.2f).mod (M::Env2, cut (0), oct (1.5f))
        .mod (M::Velocity, cut (0), oct (1.0f))
        .env (0, 0.002f, 1.0f, 0.25f, 0.5f)
        .delay (EighthD, 0.3f, 0.18f).reverb (0.18f, 1.8f)
        .macro (0, "DEPTH", 0.8f)
        .macro (1, "SPEED").mod (M::Macro2, lfoRate (0), rateX2)
        .macro (2, "TONE").mod (M::Macro3, cut (0), oct (1.5f))
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "lo-fi", "soft", "warm", "plucky", "wavetable", "velocity", "mod-wheel", "aftertouch" });

    b.add ("Pluck", "Crest Pluck", "A pluck from the cnoidal wave: at the strike each cycle is a sharp crest between flat troughs, bright and reedy, and it relaxes toward a smooth sine as it fades. Hard notes start sharper; the mod wheel keeps the crests sharp. M1 crest, M2 relax, M3 tone, M4 room.")
        .wave (A, "Cnoidal", 0.2f).phase (A, 0.0f, 0.0f)
        .env (1, 0.0f, 0.4f, 0.0f, 0.3f).mod (M::Env2, pos (A), 0.6f)
        .mod (M::Velocity, pos (A), 0.2f)
        .mod (M::ModWheel, pos (A), 0.4f)
        .filter (0, FT::LP12, 6000.0f, 0.05f, 0.0f, 0.4f)
        .env (0, 0.001f, 0.9f, 0.0f, 0.4f).envShape (0, 0.0f, -0.35f, -0.4f)
        .chorus (0.2f).reverb (0.18f, 1.6f)
        .macro (0, "CREST").mod (M::Macro1, pos (A), 0.4f)
        .macro (1, "RELAX").mod (M::Macro2, envP (1, EnvP::Decay), 0.3f)
        .macro (2, "TONE").mod (M::Macro3, cut (0), -oct (2.0f))
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "bright", "digital", "plucky", "cnoidal", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Overtone Pluck", "A pluck whose overtones sing out one after another: a comb of harmonics sweeps up through a saw as it rings, so single overtones stand out in turn, over a plain sine. Hard notes start further along; the mod wheel slows the sweep. M1 start, M2 body, M3 length, M4 echo.")
        .wave (A, "Harmonic Comb", 0.0f, 0.7f)
        .wave (B, "Sine", 0.0f, 0.35f)
        .env (1, 0.7f, 0.5f, 1.0f, 0.5f).mod (M::Env2, pos (A), 0.6f)
        .mod (M::Velocity, pos (A), 0.15f)
        .mod (M::ModWheel, envP (1, EnvP::Attack), 0.2f)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.4f)
        .env (0, 0.001f, 1.3f, 0.0f, 0.5f)
        .delay (QuarterT, 0.3f, 0.15f).reverb (0.18f, 1.6f)
        .macro (0, "START").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "BODY").mod (M::Macro2, level (B), 0.3f)
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "experimental", "evolving", "hollow", "plucky", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Tin Pluck", "A thin, tinny metallic pluck: a sine frequency-modulated by a partner at an uneven ratio, so the strike clangs and quickly settles into a plain tone. Hard notes clang longer; the mod wheel shifts the ratio. M1 clang, M2 ratio, M3 length, M4 room.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1, 9, 14.0f)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.0f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.4f)
        .mod (M::Velocity, envP (1, EnvP::Decay), 0.08f)
        .mod (M::ModWheel, pitch (B), st (5.0f))
        .filter (0, FT::HP12, 200.0f, 0.05f)
        .env (0, 0.001f, 0.8f, 0.0f, 0.3f).envShape (0, 0.0f, -0.4f, -0.4f)
        .reverb (0.15f, 1.4f)
        .macro (0, "CLANG").mod (M::Macro1, xmodOf (A), 0.3f)
        .macro (1, "RATIO").mod (M::Macro2, pitch (B), st (7.0f))
        .macro (2, "LENGTH").mod (M::Macro3, envP (0, EnvP::Decay), 0.25f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "metallic", "thin", "digital", "plucky", "fm", "wavetable", "velocity", "mod-wheel" });

    b.add ("Pluck", "Felt Hammer", "The felt piano cut short and muffled into a pluck: a soft hammer and a quick, damped decay, with a faint sine an octave up for shape. Hard notes open it up; the mod wheel lets the notes ring longer. M1 tone, M2 length, M3 shine, M4 room.")
        .sample (A, "Felt Piano", 0.9f)
        .wave (B, "Sine", 0.0f, 0.12f).tune (B, 1)
        .filter (0, FT::LP12, 1400.0f, 0.1f, 0.0f, 0.5f)
        .mod (M::Velocity, cut (0), oct (1.2f))
        .mod (M::ModWheel, envP (0, EnvP::Decay), 0.25f)
        .env (0, 0.001f, 0.45f, 0.0f, 0.2f).envShape (0, 0.0f, -0.3f, -0.4f)
        .reverb (0.2f, 1.5f, 0.5f)
        .macro (0, "TONE").mod (M::Macro1, cut (0), oct (1.5f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.3f)
        .macro (2, "SHINE").mod (M::Macro3, level (B), 0.2f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.3f).mod (M::Macro4, pid::ReverbSize, 0.3f)
        .tags ({ "lo-fi", "soft", "warm", "short", "plucky", "sample", "wavetable", "velocity", "mod-wheel" });
}

} // namespace cnoidal::bank
