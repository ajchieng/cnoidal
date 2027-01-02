// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Factory bank, part 3: Arp, Sequence, FX, Drums.
#include "PresetBuilder.h"

namespace cnoidal::bank
{

namespace M = cno::ModSrc;
namespace FT = cno::FilterType;

void addMotionSounds (Bank& b)
{
    // =========================================================================================
    // Arp - hold a chord
    // =========================================================================================
    b.add ("Arp", "Arp Classic", "A bright trance arpeggio: a plucky, slightly detuned saw running straight up two octaves in sixteenths from any held chord. M1 cutoff, M2 decay, M3 echo, M4 space.")
        .wave (A, "Basic Shapes", 0.5f)
        .wave (B, "Basic Shapes", 0.75f, 0.5f).tune (B, 0, 0, 7.0f)
        .filter (0, FT::LP24, 500.0f, 0.25f, 0.1f, 0.4f)
        .env (1, 0.001f, 0.16f, 0.0f, 0.16f).mod (M::Env2, cut (0), oct (4.2f))
        .env (0, 0.001f, 0.3f, 0.3f, 0.15f)
        .arp (ArpMode::Up, Sixteenth, 0.5f, 2)
        .delay (EighthD, 0.4f, 0.25f).reverb (0.18f, 1.8f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "synthwave", "bright", "plucky", "rhythmic", "wavetable", "arp" });

    b.add ("Arp", "Octave Runner", "A square-wave bass arp over a sine sub: a sixteenth-note run bouncing up three octaves through a driven ladder filter; hold one note or a fifth. M1 cutoff, M2 resonance, M3 drive.")
        .wave (A, "Analog Square", 0.7f)
        .sub (SubShape::Sine, -1, 0.5f)
        .filter (0, FT::LadderLP24, 300.0f, 0.4f, 0.3f, 0.3f)
        .env (1, 0.001f, 0.12f, 0.0f, 0.1f).mod (M::Env2, cut (0), oct (4.5f))
        .env (0, 0.001f, 0.2f, 0.4f, 0.08f)
        .arp (ArpMode::Up, Sixteenth, 0.45f, 3)
        .dist (DistType::Tube, 0.3f, 0.6f).delay (Eighth, 0.3f, 0.15f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "synthwave", "electro", "punchy", "analog", "rhythmic", "wavetable", "arp" });

    b.add ("Arp", "Bubble Random", "Bubbling FM blips, each with a quick pitch bend, popping randomly out of a held chord across three octaves, scattered left and right. M1 blip, M2 edge, M3 echo, M4 space.")
        .wave (A, "Sine", 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 1)
        .xmod (A, XmodMode::FM, XmodSrc::OscB, 0.05f)
        .env (1, 0.001f, 0.1f, 0.0f, 0.1f).mod (M::Env2, xmodOf (A), 0.35f)
        .env (2, 0.001f, 0.05f, 0.0f, 0.05f).mod (M::Env3, pitch (A), st (7.0f), M::Macro1)
        .modBi (M::Random, pid::VoicePan, 0.7f)
        .env (0, 0.001f, 0.25f, 0.0f, 0.2f)
        .arp (ArpMode::Random, Sixteenth, 0.4f, 3)
        .delay (EighthT, 0.45f, 0.3f).reverb (0.3f, 2.8f)
        .macro (0, "BLIP", 0.6f)
        .macro (1, "EDGE").mod (M::Macro2, xmodOf (A), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "electro", "wide", "digital", "rhythmic", "wavetable", "fm", "arp" });

    b.add ("Arp", "Pulse Rain", "Short pulses of two pulse waves an octave apart, their width shifting, rain down three octaves in sixteenths while a chord is held, into ping-pong echoes. M1 pulse width, M2 length, M3 echo, M4 space.")
        .wave (A, "Pulse Width", 0.5f)
        .wave (B, "Pulse Width", 0.2f, 0.5f).tune (B, 1)
        .lfo (0, LfoShape::triangle(), Bars2, LfoMode::Free).mod (M::Lfo1, pos (A), 0.3f)
        .filter (0, FT::LP12, 5000.0f, 0.1f, 0.0f, 0.3f)
        .env (0, 0.001f, 0.12f, 0.0f, 0.1f)
        .arp (ArpMode::Down, Sixteenth, 0.3f, 3)
        .delay (EighthD, 0.55f, 0.35f).reverb (0.25f, 2.5f)
        .macro (0, "PULSE").mod (M::Macro1, pos (B), 0.6f)
        .macro (1, "LENGTH").mod (M::Macro2, envP (0, EnvP::Decay), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayFb, 0.25f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "synthwave", "ambient", "bright", "wide", "plucky", "wavetable", "arp" });

    b.add ("Arp", "Glass Steps", "Play a chord and glass bells step up and down two octaves in eighths, a glass tone with a sampled glass hit, into a long echo. M1 glass, M2 echo, M3 space.")
        .wave (A, "Glass", 0.5f)
        .sample (B, "Glass Hit", 0.5f)
        .env (0, 0.001f, 0.8f, 0.0f, 0.8f)
        .arp (ArpMode::UpDown, Eighth, 0.6f, 2)
        .delay (Quarter, 0.4f, 0.25f).reverb (0.38f, 4.0f, 0.85f)
        .macro (0, "GLASS").mod (M::Macro1, pos (A), -0.5f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "pop", "bright", "glassy", "long", "wavetable", "sample", "arp" });

    b.add ("Arp", "Acid Arp", "A squelchy, gritty acid arpeggio: hold a few notes and they repeat as played in swung sixteenths through a tube-driven wavetable. M1 squelch, M2 decay, M3 drive, M4 echo.")
        .wave (A, "Acid", 0.2f).phase (A, 0.0f, 0.0f)
        .env (1, 0.001f, 0.14f, 0.0f, 0.1f).mod (M::Env2, pos (A), 0.6f)
        .mod (M::Velocity, pos (A), 0.15f)
        .lfo (0, LfoShape::sine(), Bars4, LfoMode::Free).mod (M::Lfo1, pos (A), 0.12f)
        .env (0, 0.001f, 0.2f, 0.5f, 0.05f)
        .mono (0.03f)
        .arp (ArpMode::Played, Sixteenth, 0.55f, 1, 0.2f)
        .dist (DistType::Tube, 0.45f, 0.8f).delay (EighthD, 0.35f, 0.18f)
        .macro (0, "SQUELCH").mod (M::Macro1, pos (A), 0.25f)
        .macro (1, "DECAY").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .macro (3, "ECHO").mod (M::Macro4, pid::DelayMix, 0.3f)
        .tags ({ "techno", "electro", "bright", "gritty", "rhythmic", "velocity", "wavetable", "arp", "mono" });

    b.add ("Arp", "Dream Sequence", "A warm, chorused arp that rises and falls through a held chord in eighth triplets, each note layered with a sampled pad, trailing a long echo. M1 pad, M2 echo, M3 space.")
        .wave (A, "Electric Piano", 0.2f)
        .wave (B, "Sine", 0.0f, 0.4f).tune (B, 1)
        .sample (C, "Warm Pad", 0.35f)
        .env (0, 0.003f, 0.5f, 0.2f, 0.6f)
        .arp (ArpMode::UpDown, EighthT, 0.7f, 2)
        .chorus (0.35f).delay (Quarter, 0.45f, 0.28f).reverb (0.4f, 4.5f, 0.85f)
        .macro (0, "PAD").mod (M::Macro1, level (C), 0.4f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "lo-fi", "downtempo", "r&b", "warm", "soft", "dreamy", "wavetable", "sample", "arp" });

    b.add ("Arp", "Chord Pulse", "A pulsing chord arp: the whole held chord stabs in short eighths, a wide, detuned unison stack doubled an octave down, the filter snapping shut. M1 cutoff, M2 length, M3 echo, M4 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 3, 0.22f)
        .wave (B, "Basic Shapes", 0.75f, 0.5f).tune (B, -1)
        .filter (0, FT::LP24, 400.0f, 0.2f, 0.2f, 0.3f)
        .env (1, 0.001f, 0.18f, 0.0f, 0.15f).mod (M::Env2, cut (0), oct (4.5f))
        .env (0, 0.001f, 0.25f, 0.2f, 0.12f)
        .arp (ArpMode::Chord, Eighth, 0.45f, 1)
        .comp (-18.0f, 4.0f, 3.0f).delay (EighthD, 0.3f, 0.18f).reverb (0.2f, 1.8f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "LENGTH").mod (M::Macro2, envP (1, EnvP::Decay), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "house", "synthwave", "punchy", "rhythmic", "short", "wavetable", "arp", "unison" });

    b.add ("Arp", "Dotted Motion", "A syncopated arp in dotted sixteenths: while you hold a chord, an FM tone over a sub-octave layer climbs against the beat into ping-pong echoes. M1 edge, M2 echo, M3 space.")
        .wave (A, "FM 2-1", 0.15f, 1.0f)
        .wave (B, "Basic Shapes", 0.25f, 0.65f).tune (B, -1)
        .env (1, 0.001f, 0.2f, 0.0f, 0.2f).mod (M::Env2, pos (A), 0.3f)
        .env (0, 0.001f, 0.35f, 0.1f, 0.25f)
        .arp (ArpMode::Up, SixteenthD, 0.6f, 2)
        .delay (Eighth, 0.5f, 0.3f).reverb (0.3f, 3.0f)
        .macro (0, "EDGE").mod (M::Macro1, pos (A), 0.3f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayFb, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "downtempo", "warm", "soft", "rhythmic", "wavetable", "arp" });

    // =========================================================================================
    // Sequence - rhythm from the LFOs
    // =========================================================================================
    {
        static const float steps[8] = { 1.0f, 0.3f, 0.6f, 0.15f, 0.8f, 0.4f, 0.55f, 0.1f };
        b.add ("Sequence", "Step Filter", "A stepped filter pattern: with a chord held down, a detuned unison pad's resonant filter jumps through eight steps every half bar. Redraw LFO 1 to change the pattern. M1 depth, M2 resonance, M3 echo, M4 space.")
            .wave (A, "Basic Shapes", 0.5f).unison (A, 5, 0.25f)
            .wave (B, "Basic Shapes", 0.75f, 0.5f).tune (B, -1)
            .filter (0, FT::LP24, 250.0f, 0.35f, 0.2f, 0.2f)
            .lfo (0, LfoShape::steps (8, steps), Half, LfoMode::Free).lfoSmooth (0, 0.08f)
            .modUni (M::Lfo1, cut (0), oct (5.0f), M::Macro1)
            .env (0, 0.01f, 1.0f, 1.0f, 0.4f)
            .delay (EighthD, 0.35f, 0.2f).reverb (0.22f, 2.2f)
            .macro (0, "DEPTH", 0.9f)
            .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.35f)
            .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
            .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "techno", "trance", "wide", "rhythmic", "wavetable", "unison" });
    }

    {
        static const float gate[16] = { 1, 0, 1, 1,  0, 1, 1, 0,  1, 0, 1, 0,  1, 1, 0, 1 };
        b.add ("Sequence", "Trance Gate", "A trance gate on a wide unison pad: a sixteen-step chop that repeats the same pattern every bar while you hold a chord. Redraw LFO 1 for your own rhythm. M1 cutoff, M2 softer edges, M3 echo, M4 space.")
            .wave (A, "Basic Shapes", 0.5f).unison (A, 7, 0.3f, 0.75f, 1.0f)
            .wave (B, "Basic Shapes", 0.5f, 0.6f).tune (B, 1).unison (B, 3, 0.28f)
            .filter (0, FT::LP12, 2200.0f, 0.1f, 0.0f, 0.3f)
            .lfo (0, LfoShape::steps (16, gate), Bar1, LfoMode::Free).lfoSmooth (0, 0.1f)
            .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f)
            .env (0, 0.01f, 1.0f, 1.0f, 0.5f)
            .voices (8)
            .delay (EighthD, 0.4f, 0.25f).reverb (0.3f, 3.0f)
            .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
            .macro (1, "SOFTEN").mod (M::Macro2, lfoParam (0, LfoP::Smooth), 0.4f)
            .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
            .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "wide", "punchy", "rhythmic", "wavetable", "unison" });
    }

    {
        static const float frames[8] = { 0.0f, 0.45f, 0.2f, 0.8f, 0.35f, 1.0f, 0.6f, 0.15f };
        b.add ("Sequence", "Wave Stepper", "A glitchy digital tone that never settles: hold a note and it jumps to a new waveform every sixteenth, over a steady sine an octave down. M1 depth, M2 glide between steps, M3 echo.")
            .wave (A, "Digital Chaos", 0.0f).unison (A, 2, 0.1f)
            .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
            .lfo (0, LfoShape::steps (8, frames), Half, LfoMode::Free).lfoSmooth (0, 0.05f)
            .modUni (M::Lfo1, pos (A), 1.0f, M::Macro1)
            .filter (0, FT::LP12, 6000.0f, 0.1f)
            .env (0, 0.005f, 1.0f, 1.0f, 0.3f)
            .delay (Eighth, 0.35f, 0.2f).reverb (0.2f, 2.0f)
            .macro (0, "DEPTH", 1.0f)
            .macro (1, "GLIDE").mod (M::Macro2, lfoParam (0, LfoP::Smooth), 0.5f)
            .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .tags ({ "experimental", "bright", "digital", "glitchy", "wavetable", "unison" });
    }

    {
        static const float notes[8] = { 0.0f, 0.0f, 1.0f, 0.0f, 7.0f / 12.0f, 0.0f, 10.0f / 12.0f, 1.0f };
        b.add ("Sequence", "Pitch Pattern", "Hold one key and it plays an eight-note riff by itself: one LFO steps the pitch, another plucks the filter on every sixteenth. M1 cutoff, M2 pluck depth, M3 echo.")
            .wave (A, "Basic Shapes", 0.5f)
            .wave (B, "Basic Shapes", 0.75f, 0.5f)
            .lfo (0, LfoShape::steps (8, notes), Half, LfoMode::Trigger)
            .modUni (M::Lfo1, pitch (A), st (12.0f)).modUni (M::Lfo1, pitch (B), st (12.0f))
            .lfo (1, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger).modUni (M::Lfo2, cut (0), oct (3.5f), M::Macro2)
            .filter (0, FT::LP24, 350.0f, 0.3f, 0.2f, 0.3f)
            .env (0, 0.002f, 1.0f, 1.0f, 0.15f)
            .mono (0.0f)
            .delay (EighthD, 0.35f, 0.2f).reverb (0.15f, 1.6f)
            .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
            .macro (1, "PLUCK", 0.9f)
            .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .tags ({ "techno", "electro", "plucky", "rhythmic", "wavetable", "mono" });
    }

    {
        LfoShape pump;
        pump.add (0.0f, 0.0f, -0.45f);
        pump.add (0.7f, 1.0f);
        pump.add (1.0f, 1.0f);
        b.add ("Sequence", "Sidechain Pump", "A wide, pumping unison pad and sine sub: any held chord ducks on every beat as if sidechained, then rises back. M1 pump depth, M2 cutoff, M3 space.")
            .wave (A, "Basic Shapes", 0.5f).unison (A, 7, 0.3f, 0.75f, 1.0f)
            .wave (B, "Basic Shapes", 0.5f, 0.6f).tune (B, 1).unison (B, 3, 0.26f)
            .sub (SubShape::Sine, -1, 0.5f)
            .filter (0, FT::LP12, 1400.0f, 0.1f, 0.0f, 0.3f)
            .lfo (0, pump, Quarter, LfoMode::Free)
            .amp (1.0f).modUni (M::Lfo1, pid::AmpLevel, 0.85f, M::Macro1).modUni (M::Macro1, pid::AmpLevel, -0.85f)
            .env (0, 0.05f, 1.0f, 1.0f, 0.6f)
            .voices (8)
            .reverb (0.25f, 2.5f)
            .macro (0, "PUMP", 1.0f)
            .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (3.0f))
            .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "house", "trance", "warm", "wide", "rhythmic", "wavetable", "unison" });
    }

    b.add ("Sequence", "Poly Motion", "Hold a chord and three LFOs of different lengths move this pad's filter, wavetable and panning against each other, over two comb wavetables an octave apart. M1 filter depth, M2 resonance, M3 echo, M4 space.")
        .wave (A, "Harmonic Comb", 0.2f).unison (A, 3, 0.15f)
        .wave (B, "Comb Sweep", 0.3f, 0.6f).tune (B, -1)
        .filter (0, FT::LP24, 400.0f, 0.25f, 0.1f, 0.2f)
        .lfo (0, LfoShape::sawDown(), EighthD, LfoMode::Free).modUni (M::Lfo1, cut (0), oct (3.5f), M::Macro1)
        .lfo (1, LfoShape::triangle(), Bar1, LfoMode::Free).mod (M::Lfo2, pos (A), 0.3f)
        .lfo (2, LfoShape::sine(), Quarter, LfoMode::Free).mod (M::Lfo3, pid::VoicePan, 0.5f)
        .env (0, 0.02f, 1.0f, 1.0f, 0.5f)
        .delay (Eighth, 0.4f, 0.22f).reverb (0.28f, 2.8f)
        .macro (0, "DEPTH", 0.85f)
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.35f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "experimental", "wide", "evolving", "wavetable", "unison" });

    {
        static const float walk[8] = { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 3.0f / 12.0f, 0.0f, 10.0f / 12.0f };
        b.add ("Sequence", "Robot Walk", "A stepping bass riff from one held low key: a tube-driven square and saw, plucked by the ladder filter each sixteenth, dry and gritty. M1 cutoff, M2 resonance, M3 drive.")
            .wave (A, "Analog Square", 0.6f)
            .wave (B, "Analog Saw", 0.8f, 0.6f).tune (B, 0, 0, 7.0f)
            .lfo (0, LfoShape::steps (8, walk), Half, LfoMode::Trigger)
            .modUni (M::Lfo1, pitch (A), st (12.0f)).modUni (M::Lfo1, pitch (B), st (12.0f))
            .lfo (1, LfoShape::pulseDecay(), Sixteenth, LfoMode::Trigger).modUni (M::Lfo2, cut (0), oct (3.2f))
            .filter (0, FT::LadderLP24, 220.0f, 0.45f, 0.4f, 0.3f)
            .env (0, 0.002f, 1.0f, 1.0f, 0.1f)
            .mono (0.02f)
            .dist (DistType::Tube, 0.35f, 0.7f)
            .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
            .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.25f)
            .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "techno", "electro", "punchy", "analog", "rhythmic", "dry", "wavetable", "mono" });
    }

    // ---- the step sequencers, S1 and S2 ----
    b.add ("Sequence", "Broken Gate", "A stuttering gated pad: held chords chop in sixteenths, some steps firing only now and then, so the rhythm keeps changing. M1 smooths the gate, M2 cutoff, M3 echo, M4 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 7, 0.3f, 0.75f, 1.0f)
        .wave (B, "Basic Shapes", 0.5f, 0.6f).tune (B, 1).unison (B, 3, 0.28f)
        .filter (0, FT::LP12, 2400.0f, 0.1f, 0.0f, 0.3f)
        .seq (0, { 1, -1, 1, 1,  -1, 1, 1, -1,  1, -1, 1, 1,  1, -1, 1, 1 }, Sixteenth)
        .seqChance (0, { 1, 1, 0.5f, 1,  1, 0.6f, 1, 1,  1, 1, 0.4f, 0.7f,  1, 1, 0.5f, 1 })
        // every step slides, over no time at all until M1 ("STEADY") gives the slides a length
        .seqSlides (0, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 }, 0.0f)
        .amp (0.5f).modBi (M::Seq1, pid::AmpLevel, 0.5f)
        .env (0, 0.01f, 1.0f, 1.0f, 0.5f)
        .voices (8)
        .delay (EighthD, 0.4f, 0.25f).reverb (0.3f, 3.0f)
        .macro (0, "STEADY").mod (M::Macro1, seqParam (0, SeqP::Glide), 0.3f)
        .macro (1, "CUTOFF").mod (M::Macro2, cut (0), oct (2.5f))
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "electro", "evolving", "glitchy", "rhythmic", "wavetable", "sequencer", "unison" });

    b.add ("Sequence", "Slide Line", "A dark acid bass line from one held low note: saw over square sub, a resonant filter sliding between sixteen swung steps, accents on the beats. M1 cutoff, M2 resonance, M3 slide, M4 drive.")
        .wave (A, "Analog Saw", 0.3f).phase (A, 0.0f, 0.0f)
        .sub (SubShape::Square, -1, 0.35f)
        .filter (0, FT::LadderLP24, 260.0f, 0.55f, 0.25f, 0.3f)
        .seq (0, { -1, 0.2f, -0.6f, 0.7f,  -1, -0.2f, 0.9f, -0.5f,  -1, 0.4f, -0.8f, 1,  -0.4f, 0.1f, 0.6f, -0.9f }, Sixteenth, SeqMode::Trigger)
        .seqSlides (0, { 4, 7, 12, 15 }, 0.6f).seqSwing (0, 0.18f)
        .modBi (M::Seq1, cut (0), oct (2.2f))
        .seq (1, { 1, -1, -1, -1 }, Sixteenth, SeqMode::Trigger).seqSwing (1, 0.18f)
        .modBi (M::Seq2, pid::AmpLevel, 0.15f)
        .env (0, 0.002f, 1.0f, 1.0f, 0.1f)
        .mono (0.04f)
        .dist (DistType::Tube, 0.25f, 0.6f).delay (EighthD, 0.25f, 0.12f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (3.0f))
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.3f)
        .macro (2, "SLIDE").mod (M::Macro3, seqParam (0, SeqP::Glide), 0.4f)
        .macro (3, "DRIVE").mod (M::Macro4, pid::DistDrive, 0.5f)
        .tags ({ "techno", "electro", "dark", "analog", "rhythmic", "wavetable", "sequencer", "mono" });

    b.add ("Sequence", "Chord Colours", "Play chords one after another and each chord takes a new colour: the step sequencer gives this detuned pad the next vowel wavetable and brightness. M1 colour depth, M2 brightness depth, M3 space.")
        .wave (A, "Vowels", 0.5f).unison (A, 3, 0.15f)
        .wave (B, "Basic Shapes", 0.6f, 0.45f).tune (B, -1)
        .filter (0, FT::LP24, 1800.0f, 0.15f, 0.0f, 0.3f)
        .seq (0, { -0.8f, 0.3f, -0.2f, 0.9f, -0.5f, 0.6f }, Quarter, SeqMode::PerNote)
        .modBi (M::Seq1, pos (A), 0.45f, M::Macro1)
        .seq (1, { 0.0f, 0.6f, -0.4f, 0.9f, -0.7f }, Quarter, SeqMode::PerNote)
        .modBi (M::Seq2, cut (0), oct (1.5f), M::Macro2)
        .env (0, 0.04f, 1.0f, 1.0f, 0.8f)
        .reverb (0.3f, 3.2f)
        .macro (0, "COLOUR", 1.0f)
        .macro (1, "BRIGHT", 1.0f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "downtempo", "evolving", "soft", "wavetable", "sequencer", "unison" });

    b.add ("Sequence", "Random Garden", "A generative glass pattern: hold a note or two and it picks pentatonic notes at random, with rests, ringing into a long dotted echo and reverb. M1 rests, M2 echo, M3 space.")
        .wave (A, "Glass", 0.4f)
        .sample (B, "Glass Hit", 0.4f)
        .seq (0, { 0.0f, 2.0f / 12.0f, 4.0f / 12.0f, 7.0f / 12.0f, 9.0f / 12.0f, 1.0f, -3.0f / 12.0f, -5.0f / 12.0f }, Eighth, SeqMode::Trigger)
        .seqOrder (0, SeqDir::Random)
        .modBi (M::Seq1, pitch (A), st (12.0f)).modBi (M::Seq1, pitch (B), st (12.0f))
        .seq (1, { 1, -1 }, Sixteenth, SeqMode::Trigger)
        .seqChance (1, { 1, 1, 0.55f, 1, 0.7f, 1, 0.45f, 1 })
        .modBi (M::Seq2, pid::AmpLevel, 0.5f)
        .amp (0.5f)
        .env (0, 0.001f, 1.0f, 1.0f, 0.6f)
        .delay (QuarterD, 0.45f, 0.3f).reverb (0.4f, 4.5f, 0.85f)
        .macro (0, "RESTS").mod (M::Macro1, pid::AmpLevel, -0.2f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayMix, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "ambient", "experimental", "evolving", "glassy", "wavetable", "sample", "sequencer" });

    b.add ("Sequence", "Ping Pong Pluck", "A dark, swung pluck pattern: the filter plucks a held chord in sixteenths, its steps ping-ponging up and down, with a square layered an octave up. M1 cutoff, M2 swing, M3 echo, M4 space.")
        .wave (A, "Basic Shapes", 0.75f)
        .wave (B, "Analog Square", 0.4f, 0.5f).tune (B, 1)
        .filter (0, FT::LP24, 600.0f, 0.3f, 0.1f, 0.4f)
        .seq (0, { -1, -0.4f, 0.2f, 0.8f, 0.4f, -0.1f }, Sixteenth)
        .seqOrder (0, SeqDir::PingPong).seqSwing (0, 0.25f)
        .modBi (M::Seq1, cut (0), oct (2.4f))
        .env (0, 0.002f, 1.0f, 1.0f, 0.25f)
        .delay (EighthD, 0.35f, 0.25f).reverb (0.22f, 2.2f)
        .macro (0, "CUTOFF").mod (M::Macro1, cut (0), oct (2.5f))
        .macro (1, "SWING").mod (M::Macro2, seqParam (0, SeqP::Swing), 0.5f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "house", "lo-fi", "plucky", "soft", "rhythmic", "wavetable", "sequencer" });

    b.add ("Sequence", "Wave Walk", "A one-shot wavetable walk: play a note and a bright digital tone steps once through eight waveforms, sliding between some, then settles on the last. M1 walk depth, M2 slide, M3 space.")
        .wave (A, "Digital Chaos", 0.5f).unison (A, 3, 0.12f)
        .wave (B, "Sine", 0.0f, 0.5f).tune (B, -1)
        .seq (0, { -1, -0.6f, -0.1f, -0.4f, 0.3f, 0.0f, 0.7f, 1.0f }, Eighth, SeqMode::OneShot)
        .seqSlides (0, { 3, 5, 8 }, 0.8f)
        .modBi (M::Seq1, pos (A), 0.5f, M::Macro1)
        .filter (0, FT::LP12, 6000.0f, 0.1f)
        .env (0, 0.005f, 1.0f, 1.0f, 0.4f)
        .reverb (0.25f, 2.5f)
        .macro (0, "DEPTH", 1.0f)
        .macro (1, "SLIDE").mod (M::Macro2, seqParam (0, SeqP::Glide), 0.5f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "evolving", "digital", "glitchy", "wavetable", "sequencer", "unison" });

    b.add ("Sequence", "Sample Hold Filter", "A bright, bubbling random-filter pattern over a held chord: a unison pad's resonant filter lands on a new pitch every sixteenth, as in early computer music. M1 depth, M2 resonance, M3 echo, M4 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 3, 0.2f)
        .filter (0, FT::LP24, 400.0f, 0.6f, 0.1f)
        .lfo (0, LfoShape::triangle(), Sixteenth, LfoMode::Free).lfoRandom (0, false)
        .modUni (M::Lfo1, cut (0), oct (5.0f), M::Macro1)
        .env (0, 0.01f, 1.0f, 1.0f, 0.3f)
        .delay (Eighth, 0.4f, 0.25f).reverb (0.2f, 2.0f)
        .macro (0, "DEPTH", 0.9f)
        .macro (1, "RESONANCE").mod (M::Macro2, reso (0), 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .macro (3, "SPACE").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "experimental", "electro", "bright", "glitchy", "rhythmic", "wavetable", "unison" });

    // =========================================================================================
    // FX
    // =========================================================================================
    b.add ("FX", "Riser", "A four-second riser: hold a key and a wide seven-voice stack climbs two octaves in pitch above white noise, the filter opening, a tremolo quickening. M1 longer, M2 noise, M3 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 7, 0.4f, 0.8f, 1.0f)
        .noise (NoiseType::White, 0.5f, 0.2f)
        .filter (0, FT::LP24, 300.0f, 0.3f, 0.1f)
        .env (1, 4.0f, 0.1f, 1.0f, 0.1f).envShape (1, 0.25f, 0.0f, 0.0f)
        .mod (M::Env2, pitch (A), st (24.0f)).mod (M::Env2, cut (0), oct (5.5f))
        .lfoHz (0, LfoShape::square(), 4.0f, LfoMode::Trigger).lfoSmooth (0, 0.06f)
        .mod (M::Env2, lfoRate (0), rateX2 * 2.0f).modUni (M::Lfo1, pid::AmpLevel, -0.35f)
        .env (0, 2.5f, 0.1f, 1.0f, 0.08f).envShape (0, 0.3f, 0.0f, 0.0f)
        .mono (0.0f, false)
        .reverb (0.3f, 3.0f)
        .macro (0, "LENGTH").mod (M::Macro1, envP (1, EnvP::Attack), 0.15f).mod (M::Macro1, envP (0, EnvP::Attack), 0.15f)
        .macro (1, "NOISE").mod (M::Macro2, pid::NoiseLevel, 0.4f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "cinematic", "bright", "long", "wavetable", "unison", "mono" });

    b.add ("FX", "Downlifter", "A downlifter: hit a key and a bright burst of detuned unison and white noise falls two octaves, closing down over four seconds. M1 longer, M2 noise, M3 space.")
        .wave (A, "Basic Shapes", 0.5f).unison (A, 7, 0.4f, 0.8f, 1.0f)
        .noise (NoiseType::White, 0.6f, 0.3f)
        .filter (0, FT::LP24, 150.0f, 0.3f)
        .env (1, 0.001f, 4.0f, 0.0f, 1.0f).envShape (1, 0.0f, -0.2f, -0.45f)
        .mod (M::Env2, pitch (A), st (24.0f)).mod (M::Env2, cut (0), oct (6.5f))
        .env (0, 0.005f, 4.5f, 0.0f, 1.0f).envShape (0, 0.0f, -0.15f, -0.45f)
        .mono (0.0f, false)
        .reverb (0.35f, 4.0f, 0.8f)
        .macro (0, "LENGTH").mod (M::Macro1, envP (1, EnvP::Decay), 0.15f).mod (M::Macro1, envP (0, EnvP::Decay), 0.15f)
        .macro (1, "NOISE").mod (M::Macro2, pid::NoiseLevel, 0.3f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "electro", "bright", "long", "wavetable", "unison", "mono" });

    b.add ("FX", "Impact", "A hit: a tube-driven sine boom two octaves down, falling in pitch, under a burst of noise and metal, then a very long reverb tail. M1 boom, M2 metal, M3 tail.")
        .wave (A, "Sine").tune (A, -2).phase (A, 0.0f, 0.0f)
        .wave (B, "Ring Metal", 0.6f, 0.0f).tune (B, -1)
        .noise (NoiseType::White, 0.0f, -0.3f)
        .env (1, 0.0005f, 0.25f, 0.0f, 0.2f).mod (M::Env2, pitch (A), st (30.0f))
        .env (2, 0.0005f, 0.5f, 0.0f, 0.5f).modUni (M::Env3, pid::NoiseLevel, 0.8f).modUni (M::Env3, level (B), 0.5f)
        .env (0, 0.0005f, 3.5f, 0.0f, 3.0f).envShape (0, 0.0f, -0.5f, -0.45f)
        .mono (0.0f, false)
        .dist (DistType::Tube, 0.5f, 0.8f).reverb (0.5f, 8.0f, 1.0f, 0.5f).comp (-20.0f, 4.0f, 4.0f)
        .macro (0, "BOOM").mod (M::Macro1, envP (1, EnvP::Decay), 0.2f)
        .macro (1, "METAL").mod (M::Macro2, pos (B), 0.4f)
        .macro (2, "TAIL").mod (M::Macro3, pid::ReverbDecay, 0.2f)
        .tags ({ "cinematic", "metallic", "deep", "percussive", "long", "wavetable", "mono" });

    b.add ("FX", "Laser Zap", "A quick, bright laser zap: a sync sine diving in pitch and dying within a third of a second, ping-ponging in sixteenths. Higher keys fire shorter, brighter shots. M1 zap length, M2 echo.")
        .wave (A, "Sync Sine", 0.3f, 1.0f).phase (A, 0.0f, 0.0f)
        .env (1, 0.0005f, 0.18f, 0.0f, 0.15f).envShape (1, 0.0f, -0.5f, -0.45f)
        .mod (M::Env2, pitch (A), st (40.0f)).mod (M::Env2, pos (A), 0.4f)
        .env (0, 0.0005f, 0.3f, 0.0f, 0.2f)
        .mono (0.0f, false)
        .delay (Sixteenth, 0.5f, 0.3f).reverb (0.2f, 1.5f)
        .macro (0, "LENGTH").mod (M::Macro1, envP (1, EnvP::Decay), 0.25f).mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "ECHO").mod (M::Macro2, pid::DelayFb, 0.3f)
        .tags ({ "electro", "chiptune", "bright", "digital", "short", "wavetable", "mono" });

    b.add ("FX", "Alarm", "A hard-clipped, two-tone alarm siren that steps between its two pitches about twice a second and keeps going until you let go. M1 speed, M2 wider interval, M3 distortion.")
        .wave (A, "Basic Shapes", 0.75f)
        .wave (B, "Basic Shapes", 0.5f, 0.5f)
        .lfoHz (0, LfoShape::square(), 2.2f, LfoMode::Trigger).lfoSmooth (0, 0.04f)
        .modUni (M::Lfo1, pitch (A), st (5.0f)).modUni (M::Lfo1, pitch (B), st (5.0f))
        .modUni (M::Macro2, pitch (A), st (7.0f), M::Lfo1).modUni (M::Macro2, pitch (B), st (7.0f), M::Lfo1)
        .filter (0, FT::BP12, 1500.0f, 0.3f)
        .env (0, 0.005f, 1.0f, 1.0f, 0.1f)
        .mono (0.0f)
        .dist (DistType::HardClip, 0.4f, 0.7f).reverb (0.2f, 1.5f)
        .macro (0, "SPEED").mod (M::Macro1, lfoRate (0), rateX2 * 2.0f)
        .macro (1, "INTERVAL")
        .macro (2, "DISTORT").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "electro", "bright", "rhythmic", "wavetable", "mono" });

    b.add ("FX", "Noise Sweep", "A white-noise sweep: a resonant band-pass climbing and falling back over two bars, over and over while held; the mod wheel pushes it higher. M1 resonance, M2 phaser, M3 space.")
        .off (A)
        .noise (NoiseType::White, 0.8f, 0.0f)
        .filter (0, FT::BP24, 300.0f, 0.55f)
        .lfo (0, LfoShape::triangle(), Bars2, LfoMode::Trigger).modUni (M::Lfo1, cut (0), oct (5.5f))
        .mod (M::ModWheel, cut (0), oct (3.0f))
        .env (0, 0.3f, 1.0f, 1.0f, 0.8f)
        .phaser (0.0f, 0.2f, 0.7f, 1200.0f, 0.6f).delay (Eighth, 0.3f, 0.15f).reverb (0.3f, 3.0f)
        .macro (0, "RESONANCE").mod (M::Macro1, reso (0), 0.35f)
        .macro (1, "PHASER").mod (M::Macro2, pid::PhaserMix, 0.6f)
        .macro (2, "SPACE").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "trance", "electro", "wide", "airy", "noisy", "mod-wheel" });

    b.add ("FX", "Data Stream", "Bright computer blips: a band-passed wave leaping at random within two octaves, fourteen new pitches a second, echoed in sixteenths. M1 speed, M2 focus, M3 crush.")
        .wave (A, "Basic Shapes", 0.75f).phase (A, 0.0f, 0.0f).tune (A, 1)
        .lfoHz (0, LfoShape::triangle(), 14.0f, LfoMode::Trigger).lfoRandom (0, false)
        .modUni (M::Lfo1, pitch (A), st (24.0f))
        .filter (0, FT::BP12, 2500.0f, 0.3f)
        .env (0, 0.001f, 1.0f, 1.0f, 0.05f)
        .mono (0.0f)
        .dist (DistType::Bitcrush, 0.3f, 0.0f).delay (Sixteenth, 0.4f, 0.25f).reverb (0.15f, 1.2f)
        .macro (0, "SPEED").mod (M::Macro1, lfoRate (0), rateX2 * 2.0f)
        .macro (1, "FOCUS").mod (M::Macro2, cut (0), oct (1.5f)).mod (M::Macro2, reso (0), 0.4f)
        .macro (2, "CRUSH").mod (M::Macro3, pid::DistMix, 0.8f)
        .tags ({ "experimental", "bright", "digital", "glitchy", "wavetable", "mono" });

    b.add ("FX", "Sub Drop", "A deep sub drop: a soft-clipped sine that dives into the sub range and fades out as it falls. M1 longer, M2 distortion.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f).tune (A, -1)
        .env (1, 0.001f, 2.2f, 0.0f, 0.5f).envShape (1, 0.0f, -0.25f, -0.45f).mod (M::Env2, pitch (A), st (30.0f))
        .env (0, 0.001f, 2.6f, 0.0f, 0.5f).envShape (0, 0.0f, 0.2f, -0.45f)
        .mono (0.0f, false)
        .dist (DistType::SoftClip, 0.3f, 0.8f)
        .macro (0, "LENGTH").mod (M::Macro1, envP (1, EnvP::Decay), 0.15f).mod (M::Macro1, envP (0, EnvP::Decay), 0.15f)
        .macro (1, "DISTORT").mod (M::Macro2, pid::DistDrive, 0.5f)
        .tags ({ "hip-hop", "trap", "deep", "sub", "dry", "wavetable", "mono" });

    b.add ("FX", "Radio Static", "Radio static between stations: crackle and a noise wave through a band-pass drifting at random, cut by stepped dropouts, about nine a second. M1 tuning, M2 dropouts, M3 crush.")
        .off (A)
        .wave (B, "Noise Wave", 0.3f, 0.4f).fixedPitch (B).tune (B, 1)
        .noise (NoiseType::Crackle, 0.8f, 0.2f)
        .filter (0, FT::BP12, 1800.0f, 0.45f).gain (0, 9.0f)
        .lfoHz (0, LfoShape::triangle(), 3.0f, LfoMode::Free).lfoRandom (0, true).mod (M::Lfo1, cut (0), oct (1.5f)).mod (M::Lfo1, pos (B), 0.3f)
        .lfoHz (1, LfoShape::triangle(), 9.0f, LfoMode::Free).lfoRandom (1, false).modUni (M::Lfo2, pid::AmpLevel, -0.6f, M::Macro2)
        .env (0, 0.01f, 1.0f, 1.0f, 0.1f)
        .dist (DistType::Downsample, 0.4f, 0.0f)
        .macro (0, "TUNING").mod (M::Macro1, cut (0), oct (2.0f))
        .macro (1, "DROPOUTS", 0.6f)
        .macro (2, "CRUSH").mod (M::Macro3, pid::DistMix, 0.8f)
        .tags ({ "lo-fi", "experimental", "vintage", "noisy", "glitchy", "dry", "wavetable" });

    b.add ("FX", "UFO", "A hovering saucer: a metallic tone, a sine ring-modulated by another a fifth up, its pitch wobble speeding and slowing every five seconds, with glide. M1 wobble speed, M2 phaser, M3 echo.")
        .wave (A, "Sine", 0.0f, 1.0f)
        .wave (B, "Sine", 0.0f, 0.0f).tune (B, 0, 7)
        .xmod (A, XmodMode::RM, XmodSrc::OscB, 0.8f)
        .lfoHz (0, LfoShape::sine(), 6.0f, LfoMode::Trigger).mod (M::Lfo1, pitch (A), st (5.0f))
        .lfoHz (1, LfoShape::triangle(), 0.2f, LfoMode::Trigger).mod (M::Lfo2, lfoRate (0), rateX2 * 2.0f).mod (M::Lfo2, pitch (B), st (12.0f))
        .env (0, 0.4f, 1.0f, 1.0f, 1.5f)
        .mono (0.3f, true, false)
        .phaser (0.4f, 0.3f, 0.7f, 900.0f, 0.6f).delay (Quarter, 0.45f, 0.3f).reverb (0.35f, 4.0f)
        .macro (0, "WOBBLE").mod (M::Macro1, lfoRate (0), rateX2 * 2.0f)
        .macro (1, "PHASER").mod (M::Macro2, pid::PhaserFb, 0.25f)
        .macro (2, "ECHO").mod (M::Macro3, pid::DelayMix, 0.3f)
        .tags ({ "experimental", "evolving", "metallic", "eerie", "wavetable", "glide", "mono" });

    // =========================================================================================
    // Drums - tuned for the keys around C1
    // =========================================================================================
    b.add ("Drums", "Kick Boom", "A long, round sub kick: a soft-clipped sine that drops in pitch as it hits and booms for most of a second. It sounds an octave below the key you play, so it can be tuned to the song. M1 decay, M2 click, M3 drive.")
        .wave (A, "Sine").phase (A, 0.0f, 0.0f).tune (A, -1)
        .env (1, 0.0f, 0.09f, 0.0f, 0.05f).envShape (1, 0.0f, -0.5f, -0.45f).mod (M::Env2, pitch (A), st (30.0f))
        .env (0, 0.0005f, 0.9f, 0.0f, 0.3f).envShape (0, 0.0f, -0.25f, -0.45f)
        .mono (0.0f, false).velocity (0.4f)
        .dist (DistType::SoftClip, 0.3f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "CLICK").mod (M::Macro2, envP (1, EnvP::Decay), 0.15f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "hip-hop", "trap", "drill", "deep", "percussive", "sub", "long", "dry", "wavetable", "mono" });

    b.add ("Drums", "Kick Punch", "A short, hard kick with a click on the front: a tube-driven tone that dives in pitch, compressed, for house and techno. M1 decay, M2 click, M3 drive.")
        .wave (A, "Basic Shapes", 0.1f).phase (A, 0.0f, 0.0f).tune (A, -1, 7)
        .noise (NoiseType::White, 0.0f, 0.3f)
        .env (1, 0.0f, 0.045f, 0.0f, 0.04f).envShape (1, 0.0f, -0.55f, -0.45f).mod (M::Env2, pitch (A), st (40.0f))
        .env (2, 0.0f, 0.012f, 0.0f, 0.012f).modUni (M::Env3, pid::NoiseLevel, 0.55f, M::Macro2)
        .env (0, 0.0005f, 0.32f, 0.0f, 0.15f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.0f, false).velocity (0.4f)
        .dist (DistType::Tube, 0.45f).comp (-14.0f, 4.0f, 2.0f, 15.0f, 80.0f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.15f)
        .macro (1, "CLICK", 0.7f)
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.4f)
        .tags ({ "techno", "house", "punchy", "percussive", "short", "dry", "wavetable", "mono" });

    b.add ("Drums", "Snare Tight", "A cracking synth snare: a short tuned body that dips in pitch beneath a white-noise burst, soft-clipped. M1 snares, M2 body, M3 decay, M4 room.")
        .wave (A, "Basic Shapes", 0.25f, 0.0f).phase (A, 0.0f, 0.0f).tune (A, 1, 7)
        .noise (NoiseType::White, 0.75f, -0.25f)
        .env (1, 0.0f, 0.05f, 0.0f, 0.05f).mod (M::Env2, pitch (A), st (10.0f))
        .env (2, 0.0f, 0.11f, 0.0f, 0.1f).modUni (M::Env3, level (A), 0.85f)
        .filter (0, FT::HP12, 180.0f, 0.1f)
        .env (0, 0.0005f, 0.2f, 0.0f, 0.12f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.0f, false).velocity (0.6f)
        .dist (DistType::SoftClip, 0.3f, 0.7f).reverb (0.12f, 0.6f, 0.25f)
        .macro (0, "SNARES").mod (M::Macro1, pid::NoiseColor, 0.5f)
        .macro (1, "BODY").mod (M::Macro2, envP (2, EnvP::Decay), 0.15f)
        .macro (2, "DECAY").mod (M::Macro3, envP (0, EnvP::Decay), 0.15f)
        .macro (3, "ROOM").mod (M::Macro4, pid::ReverbMix, 0.4f)
        .tags ({ "hip-hop", "punchy", "noisy", "percussive", "short", "wavetable", "mono" });

    {
        LfoShape clap;
        clap.add (0.000f, 1.0f, -0.6f);  clap.add (0.045f, 0.05f);
        clap.add (0.045f, 1.0f, -0.6f);  clap.add (0.090f, 0.05f);
        clap.add (0.090f, 1.0f, -0.6f);  clap.add (0.140f, 0.10f);
        clap.add (0.140f, 1.0f, -0.55f); clap.add (1.000f, 0.0f);
        b.add ("Drums", "Clap", "A clap made from band-passed white noise: three quick bursts and a tail, like several pairs of hands, in a small room. The shape is LFO 1: redraw it to change the flam. M1 tail length, M2 tone, M3 room.")
            .off (A)
            .noise (NoiseType::White, 0.85f, 0.15f)
            .filter (0, FT::BP12, 1300.0f, 0.35f).filter (1, FT::HP12, 500.0f, 0.1f).gain (1, 9.0f)
            .lfoHz (0, clap, 3.3f, LfoMode::OneShot)
            .amp (0.0f).modUni (M::Lfo1, pid::AmpLevel, 1.0f)
            .env (0, 0.0f, 0.5f, 1.0f, 0.3f)
            .mono (0.0f, false).velocity (0.5f)
            .reverb (0.2f, 0.9f, 0.3f)
            .macro (0, "TAIL").mod (M::Macro1, lfoRate (0), -rateX2)
            .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.0f))
            .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "house", "hip-hop", "punchy", "noisy", "percussive", "short", "mono" });
    }

    b.add ("Drums", "Hat Closed", "A tight, metallic closed hi-hat: two ring-metal tones and white noise above 5.5 kHz, gone in about a twentieth of a second. Its pitch is fixed, so every key plays the same hat. M1 decay, M2 tone, M3 metal.")
        .wave (A, "Ring Metal", 0.85f, 0.6f).fixedPitch (A).tune (A, 3, 3)
        .wave (B, "Ring Metal", 0.6f, 0.5f).fixedPitch (B).tune (B, 3, -2, 40.0f)
        .noise (NoiseType::White, 0.7f, 0.6f)
        .filter (0, FT::HP24, 5500.0f, 0.1f).gain (0, 6.0f).filter (1, FT::LP12, 11000.0f, 0.1f)
        .env (0, 0.0003f, 0.05f, 0.0f, 0.04f).envShape (0, 0.0f, -0.3f, -0.45f)
        .mono (0.0f, false).velocity (0.7f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.25f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), -oct (1.5f))
        .macro (2, "METAL").mod (M::Macro3, level (A), 0.3f).mod (M::Macro3, level (B), 0.3f)
        .tags ({ "house", "hip-hop", "trap", "bright", "metallic", "percussive", "short", "dry", "wavetable", "mono" });

    b.add ("Drums", "Hat Open", "An open hi-hat that sizzles for about half a second, or until you let go of the key, its metal and noise high-passed. M1 decay, M2 tone, M3 metal.")
        .wave (A, "Ring Metal", 0.85f, 0.6f).fixedPitch (A).tune (A, 3, 3)
        .wave (B, "Ring Metal", 0.6f, 0.5f).fixedPitch (B).tune (B, 3, -2, 40.0f)
        .noise (NoiseType::White, 0.7f, 0.6f)
        .filter (0, FT::HP24, 5000.0f, 0.1f).gain (0, 6.0f).filter (1, FT::LP12, 11000.0f, 0.1f)
        .env (0, 0.0005f, 0.45f, 0.0f, 0.08f).envShape (0, 0.0f, -0.25f, -0.45f)
        .mono (0.0f, false).velocity (0.7f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), -oct (1.5f))
        .macro (2, "METAL").mod (M::Macro3, level (A), 0.3f).mod (M::Macro3, level (B), 0.3f)
        .tags ({ "house", "hip-hop", "trap", "bright", "metallic", "percussive", "dry", "wavetable", "mono" });

    b.add ("Drums", "Tom", "A tuned synth tom with a pitch drop and a touch of tube drive: play different notes for a whole set. M1 decay, M2 pitch drop, M3 room.")
        .wave (A, "Basic Shapes", 0.12f, 1.0f).phase (A, 0.0f, 0.0f).tune (A, 1)
        .noise (NoiseType::White, 0.0f, -0.2f)
        .env (1, 0.0f, 0.12f, 0.0f, 0.1f).envShape (1, 0.0f, -0.4f, -0.45f).mod (M::Env2, pitch (A), st (12.0f))
        .env (2, 0.0f, 0.03f, 0.0f, 0.03f).modUni (M::Env3, pid::NoiseLevel, 0.4f)
        .env (0, 0.0005f, 0.45f, 0.0f, 0.25f)
        .voices (4).velocity (0.6f)
        .dist (DistType::Tube, 0.25f, 0.6f).reverb (0.14f, 0.9f, 0.3f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.15f)
        .macro (1, "DROP").mod (M::Macro2, envP (1, EnvP::Decay), 0.2f)
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "electro", "punchy", "percussive", "short", "wavetable" });

    b.add ("Drums", "Wood Block", "A short, hollow knock: a simple wave through a resonant band-pass, gone in under a tenth of a second, with a pitch blip at the front. M1 decay, M2 pitch, M3 room.")
        .wave (A, "Basic Shapes", 0.2f, 1.0f).phase (A, 0.0f, 0.0f).tune (A, 3)
        .env (1, 0.0f, 0.01f, 0.0f, 0.01f).mod (M::Env2, pitch (A), st (6.0f))
        .filter (0, FT::BP12, 1400.0f, 0.4f, 0.0f, 0.5f)
        .env (0, 0.0003f, 0.07f, 0.0f, 0.05f).envShape (0, 0.0f, -0.4f, -0.45f)
        .voices (4).velocity (0.6f)
        .reverb (0.12f, 0.7f, 0.3f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "PITCH").mod (M::Macro2, pitch (A), st (12.0f))
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "hollow", "percussive", "short", "wavetable" });

    b.add ("Drums", "Cowbell", "A bright cowbell hit: two detuned squares about a fifth apart through a band-pass, lightly soft-clipped, as on old drum machines. M1 decay, M2 tone, M3 drive.")
        .wave (A, "Basic Shapes", 0.75f).phase (A, 0.0f, 0.0f).tune (A, 3, 0, 55.0f)
        .wave (B, "Basic Shapes", 0.75f, 0.8f).phase (B, 0.0f, 0.0f).tune (B, 3, 7, 35.0f)
        .filter (0, FT::BP12, 2640.0f, 0.3f, 0.2f)
        .env (0, 0.0003f, 0.35f, 0.0f, 0.1f).envShape (0, 0.0f, -0.55f, -0.45f)
        .voices (4).velocity (0.5f)
        .dist (DistType::SoftClip, 0.3f, 0.6f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.2f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), oct (1.0f))
        .macro (2, "DRIVE").mod (M::Macro3, pid::DistDrive, 0.5f)
        .tags ({ "hip-hop", "electro", "trap", "metallic", "percussive", "short", "dry", "wavetable" });

    b.add ("Drums", "Zap", "An electronic tom that dives through four octaves: a sine swept down in pitch and gone in under a quarter of a second. M1 dive time, M2 decay, M3 fold.")
        .wave (A, "Sine", 0.0f, 1.0f).phase (A, 0.0f, 0.0f).tune (A, 1)
        .env (1, 0.0f, 0.1f, 0.0f, 0.1f).envShape (1, 0.0f, -0.6f, -0.45f).mod (M::Env2, pitch (A), st (44.0f))
        .env (0, 0.0003f, 0.22f, 0.0f, 0.1f)
        .mono (0.0f, false).velocity (0.3f)
        .dist (DistType::Fold, 0.3f, 0.0f)
        .macro (0, "DIVE").mod (M::Macro1, envP (1, EnvP::Decay), 0.2f)
        .macro (1, "DECAY").mod (M::Macro2, envP (0, EnvP::Decay), 0.2f)
        .macro (2, "FOLD").mod (M::Macro3, pid::DistMix, 0.8f)
        .tags ({ "electro", "punchy", "percussive", "dry", "wavetable", "mono" });

    b.add ("Drums", "Crash", "A washy crash cymbal of white noise and two ringing metal tones, high-passed, that rings on for a couple of seconds. M1 decay, M2 tone, M3 room.")
        .wave (A, "Ring Metal", 0.9f, 0.6f).fixedPitch (A).tune (A, 3, 1)
        .wave (B, "Ring Metal", 0.7f, 0.5f).fixedPitch (B).tune (B, 2, 8, 27.0f)
        .noise (NoiseType::White, 0.85f, 0.5f)
        .filter (0, FT::HP12, 4000.0f, 0.1f).filter (1, FT::LP12, 13000.0f, 0.05f)
        .env (0, 0.0005f, 1.8f, 0.0f, 1.2f).envShape (0, 0.0f, -0.35f, -0.45f)
        .voices (4).velocity (0.6f)
        .reverb (0.2f, 1.8f, 0.5f)
        .macro (0, "DECAY").mod (M::Macro1, envP (0, EnvP::Decay), 0.15f)
        .macro (1, "TONE").mod (M::Macro2, cut (0), -oct (1.5f))
        .macro (2, "ROOM").mod (M::Macro3, pid::ReverbMix, 0.4f)
        .tags ({ "electro", "bright", "metallic", "noisy", "percussive", "wavetable" });
}

} // namespace cnoidal::bank
