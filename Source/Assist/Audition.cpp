// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Audition.h"

#include "Engine/Fft.h"
#include "Plugin/Library.h"

#include <complex>

namespace cnoidal::assist
{

namespace
{
    constexpr double kRate = Player::kRate;
    constexpr int kBlock = Player::kBlock;

    // The categories the bank plays with held notes (four seconds); the rest are played in short
    // notes, held a third of a second.
    bool playedHeld (const juce::String& c)
    {
        return c == "Pad" || c == "Strings" || c == "Texture" || c == "Vocal" || c == "Brass" || c == "Arp" || c == "Sequence" || c == "FX"
            || c == "Cinematic";
    }
}

// =============================================================================================
EnginePlayer::EnginePlayer()
    : engine (std::make_unique<cno::Engine>()), left ((size_t) kBlock), right ((size_t) kBlock)
{
    engine->prepare (kRate);
    pending.reserve (64);
}

EnginePlayer::~EnginePlayer() = default;

bool EnginePlayer::load (const Sound& sound)
{
    Patch patch = sound.patch;
    pruneUserTables (patch);
    auto resources = resolveResources (patch, nullptr);

    engine->requestPanic();                             // as when a preset arrives in the plug-in
    engine->setModMatrix (patch.matrix);
    engine->setLfoShapes (patch.lfos);
    engine->setFxRack (patch.fxRack);
    engine->setResources (std::move (resources));
    engine->collectGarbage();

    // A sound's own tuning, as the plug-in puts a preset's in place; one that cannot be made plays
    // as usual, as there
    cno::Tuning tuning;
    patch.tuning.toEngine (tuning);
    engine->setTuning (tuning);

    values = sound.values;
    return true;
}

void EnginePlayer::setParam (int paramId, float realValue)
{
    if (juce::isPositiveAndBelow (paramId, cno::kNumParams))
        values[paramId] = realValue;
}

void EnginePlayer::reset()
{
    engine->requestReset();
}

// Notes take the same road as in the plug-in, where they arrive as MIDI: the velocity is one of
// 127 steps.
void EnginePlayer::noteOn (int note, float velocity)
{
    cno::Event e;
    e.type = cno::Event::NoteOn;
    e.number = (uint8_t) juce::jlimit (0, 127, note);
    e.value = juce::MidiMessage::noteOn (1, note, velocity).getFloatVelocity();
    pending.push_back (e);
}

void EnginePlayer::noteOff (int note)
{
    cno::Event e;
    e.type = cno::Event::NoteOff;
    e.number = (uint8_t) juce::jlimit (0, 127, note);
    e.value = 0.0f;
    pending.push_back (e);
}

double EnginePlayer::run (int blocks, std::vector<float>* outL, std::vector<float>* outR)
{
    juce::ScopedNoDenormals noDenormals;
    const cno::Transport transport;
    double seconds = 0.0;

    for (int b = 0; b < blocks; ++b)
    {
        if (shouldStop && shouldStop())
        {
            std::fill (left.begin(), left.end(), 0.0f);
            std::fill (right.begin(), right.end(), 0.0f);
            pending.clear();
        }
        else
        {
            const auto start = juce::Time::getHighResolutionTicks();
            engine->params() = values;
            engine->process (left.data(), right.data(), kBlock, pending.data(), (int) pending.size(), transport);
            seconds += juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - start);
            pending.clear();
        }
        if (outL != nullptr) outL->insert (outL->end(), left.begin(), left.end());
        if (outR != nullptr) outR->insert (outR->end(), right.begin(), right.end());
    }
    return seconds;
}

// =============================================================================================
Level measure (const std::vector<float>& l, const std::vector<float>& r)
{
    Level v;
    double sum = 0.0;
    for (size_t i = 0; i < l.size(); ++i)
    {
        if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) { v.finite = false; continue; }
        v.peak = juce::jmax (v.peak, std::abs (l[i]), std::abs (r[i]));
        sum += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
    }
    v.rms = l.empty() ? 0.0f : (float) std::sqrt (sum / (double) l.size());
    return v;
}

namespace
{
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;
        double run (double x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    // The two K-weighting stages of ITU-R BS.1770 at any sample rate (the design libebur128 uses;
    // at 48 kHz it gives the coefficients printed in the standard).
    void kWeighting (double rate, Biquad& shelf, Biquad& highPass)
    {
        {
            const double f0 = 1681.974450955533, gainDb = 3.999843853973347, q = 0.7071752369554196;
            const double k = std::tan (cno::kPi * f0 / rate), vh = std::pow (10.0, gainDb / 20.0), vb = std::pow (vh, 0.4996667741545416);
            const double a0 = 1.0 + k / q + k * k;
            shelf.b0 = (vh + vb * k / q + k * k) / a0;
            shelf.b1 = 2.0 * (k * k - vh) / a0;
            shelf.b2 = (vh - vb * k / q + k * k) / a0;
            shelf.a1 = 2.0 * (k * k - 1.0) / a0;
            shelf.a2 = (1.0 - k / q + k * k) / a0;
        }
        {
            const double f0 = 38.13547087602444, q = 0.5003270373238773;
            const double k = std::tan (cno::kPi * f0 / rate), a0 = 1.0 + k / q + k * k;
            highPass.b0 = 1.0; highPass.b1 = -2.0; highPass.b2 = 1.0;
            highPass.a1 = 2.0 * (k * k - 1.0) / a0;
            highPass.a2 = (1.0 - k / q + k * k) / a0;
        }
    }
}

float loudness (const std::vector<float>& l, const std::vector<float>& r)
{
    Biquad shelf[2], highPass[2];
    for (int c = 0; c < 2; ++c)
        kWeighting (kRate, shelf[c], highPass[c]);

    const size_t n = juce::jmin (l.size(), r.size());
    std::vector<double> power (n);
    for (size_t i = 0; i < n; ++i)
    {
        const double a = highPass[0].run (shelf[0].run (std::isfinite (l[i]) ? l[i] : 0.0f));
        const double b = highPass[1].run (shelf[1].run (std::isfinite (r[i]) ? r[i] : 0.0f));
        power[i] = 0.5 * (a * a + b * b);
    }

    const size_t window = (size_t) (0.4 * kRate);
    double best = 0.0;
    if (n < window)         // shorter than the window: measured as the window hears it, silence after it
    {
        double sum = 0.0;
        for (size_t i = 0; i < n; ++i)
            sum += power[i];
        return (float) std::sqrt (sum / (double) window);
    }
    for (size_t start = 0; start + window <= n; start += window / 4)
    {
        double sum = 0.0;
        for (size_t i = start; i < start + window; ++i)
            sum += power[i];
        best = juce::jmax (best, sum / (double) window);
    }
    return (float) std::sqrt (best);
}

Audition audition (Player& player, const juce::String& category, double held, bool asChord)
{
    const bool low = category == "Bass" || category == "Drums";
    const bool mono = ! asChord && (low || category == "Lead" || category == "FX" || category == "Cinematic");
    const bool sustained = playedHeld (category) || held > 0.0;
    const int root = low ? 36 : (category == "Lead" || category == "Bells" || category == "Pluck" ? 60 : 48);
    const int phrase = (int) ((sustained ? juce::jmax (6.0, held * 1.5) : 0.5) * kRate / kBlock);   // two thirds of it held
    const int repeats = sustained ? 1 : 4;
    const int transpose[3] = { 0, 5, -4 };

    Audition a;
    double time = 0.0, played = 0.0;

    for (int take = 0; take < 3; ++take)
    {
        const int base = root + transpose[take];
        const std::vector<int> notes = mono ? std::vector<int> { base } : std::vector<int> { base, base + 7, base + 12, base + 16 };

        player.reset();
        player.run (8 + take * (int) (5.3 * kRate / kBlock));

        std::vector<float> l, r;
        for (int rep = 0; rep < repeats; ++rep)
        {
            for (int n : notes) player.noteOn (n, 0.8f);
            time += player.run (phrase * 2 / 3, &l, &r);
            for (int n : notes) player.noteOff (n);
            time += player.run (phrase / 3, &l, &r);
        }
        time += player.run ((int) (1.0 * kRate / kBlock), &l, &r);
        played += (double) l.size() / kRate;

        const Level level = measure (l, r);
        a.peak = juce::jmax (a.peak, level.peak);
        a.rms = juce::jmax (a.rms, level.rms);
        a.finite = a.finite && level.finite;

        a.loud = juce::jmax (a.loud, loudness (l, r));
    }

    a.load = time / played;
    return a;
}

Measured measureNote (Player& player, const juce::String& c, int noteOption)
{
    const bool low = c == "Bass" || c == "Drums";
    const bool sustained = playedHeld (c);
    const int root = noteOption >= 0 ? noteOption : (low ? 36 : (c == "Lead" || c == "Bells" || c == "Pluck" ? 60 : 48));
    const double hold = sustained ? 4.0 : 1.0;

    std::vector<float> l, r;
    player.reset();
    player.run (8);
    player.noteOn (root, 0.8f);
    player.run ((int) (hold * kRate / kBlock), &l, &r);
    player.noteOff (root);
    const size_t held = l.size();

    auto rmsOf = [&l, &r] (size_t from, size_t to)
    {
        double sum = 0.0;
        for (size_t k = from; k < to; ++k) sum += 0.5 * ((double) l[k] * l[k] + (double) r[k] * r[k]);
        return to > from ? std::sqrt (sum / (double) (to - from)) : 0.0;
    };

    // how fast it speaks: when the 10 ms level first reaches half of the loudest 10 ms
    const size_t frame = (size_t) (0.010 * kRate), hop = frame / 2;
    double loudest = 0.0;
    for (size_t k = 0; k + frame <= held; k += hop) loudest = juce::jmax (loudest, rmsOf (k, k + frame));
    double speak = hold;
    for (size_t k = 0; k + frame <= held; k += hop)
        if (rmsOf (k, k + frame) >= 0.5 * loudest) { speak = (double) k / kRate; break; }

    // how long it rings after the key is let go (down to -60 dB of its loudest moment)
    double tail = 0.0;
    for (int step = 0; step < kTailSteps; ++step)                             // at most kLongestTail
    {
        const size_t before = l.size();
        player.run (kTailStepBlocks, &l, &r);
        if (rmsOf (before, l.size()) > 0.001 * loudest)
            tail = (double) (l.size() - held) / kRate;
        else if ((double) (l.size() - held) / kRate > tail + 1.0)
            break;
    }

    // how long it rings from the strike: the key's time and the tail, or, for a note that has died
    // away under the key, until its last 10 ms within 60 dB of the loudest
    double ring = hold + tail;
    if (tail <= 0.0)
    {
        ring = 0.0;
        for (size_t end = held; end >= frame; end -= hop)
            if (rmsOf (end - frame, end) > 0.001 * loudest) { ring = (double) end / kRate; break; }
    }

    // balance and offset over the held part
    double sl = 0.0, sr2 = 0.0, mean = 0.0;
    for (size_t k = 0; k < held; ++k) { sl += (double) l[k] * l[k]; sr2 += (double) r[k] * r[k]; mean += 0.5 * (l[k] + r[k]); }
    const double rms = std::sqrt (0.5 * (sl + sr2) / (double) held);
    const double balance = 10.0 * std::log10 ((sl + 1.0e-20) / (sr2 + 1.0e-20));
    const double dc = std::abs (mean / (double) held) / juce::jmax (rms, 1.0e-9);

    // whether it holds: the last quarter second under the key against the loudest quarter second
    const size_t quarter = (size_t) (0.25 * kRate);
    double fade = 0.0;
    if (held >= 2 * quarter)
    {
        double most = 0.0;
        for (size_t k = 0; k + quarter <= held; k += quarter / 4) most = juce::jmax (most, rmsOf (k, k + quarter));
        if (most > 0.0)
            fade = 20.0 * std::log10 (juce::jmax (rmsOf (held - quarter, held) / most, 1.0e-4));
    }

    // how bright it is: see Measured. Moments more than 30 dB under the loudest one are left out,
    // so the figure for a note that has died away is not the figure of what little is left.
    const int N = 8192;
    std::vector<std::complex<double>> bins ((size_t) N);
    std::vector<double> level ((size_t) N / 2);
    struct Moment { double weighted = 0.0, total = 0.0, power = 0.0; };
    std::vector<Moment> moments;
    for (size_t start = 0; start + (size_t) N <= held; start += (size_t) N / 2)
    {
        for (int k = 0; k < N; ++k)
            bins[(size_t) k] = 0.5 * (l[start + (size_t) k] + r[start + (size_t) k]) * (0.5 - 0.5 * std::cos (2.0 * cno::kPi * k / N));
        cno::fft (bins.data(), N, false);

        Moment m;
        double top = 0.0;
        for (int k = 1; k < N / 2; ++k)
        {
            level[(size_t) k] = std::abs (bins[(size_t) k]);
            top = juce::jmax (top, level[(size_t) k]);
            m.power += level[(size_t) k] * level[(size_t) k];
        }
        for (int k = 1; k < N / 2; ++k)
            if (level[(size_t) k] >= 0.001 * top)
            {
                m.weighted += level[(size_t) k] * k * kRate / N;
                m.total += level[(size_t) k];
            }
        moments.push_back (m);
    }
    double strongest = 0.0, weighted = 0.0, total = 0.0, centreStart = 0.0, centreEnd = 0.0;
    for (const auto& m : moments) strongest = juce::jmax (strongest, m.power);
    for (const auto& m : moments)
    {
        if (m.total <= 0.0 || m.power < 0.001 * strongest) continue;
        weighted += m.weighted;
        total += m.total;
        if (juce::exactlyEqual (centreStart, 0.0)) centreStart = m.weighted / m.total;
        centreEnd = m.weighted / m.total;
    }
    const double centre = total > 0.0 ? weighted / total : 0.0;

    // pitch: the strongest repeat in the autocorrelation of a slice from the middle of the note
    const int M = 16384;
    double offset = 0.0, clarity = 0.0;
    const size_t from = juce::jmin ((size_t) (0.3 * hold * kRate), held > (size_t) M ? held - (size_t) M : (size_t) 0);
    if (from + (size_t) M <= held)
    {
        std::vector<std::complex<double>> acf ((size_t) M * 2);
        for (int k = 0; k < M; ++k) acf[(size_t) k] = 0.5 * (l[from + (size_t) k] + r[from + (size_t) k]);
        cno::fft (acf.data(), M * 2, false);
        for (auto& v : acf) v = std::norm (v);
        cno::fft (acf.data(), M * 2, true);

        const int minLag = (int) (kRate / 4000.0), maxLag = (int) (kRate / 25.0);
        int lag = minLag;
        while (lag < maxLag && acf[(size_t) lag].real() > 0.0) ++lag;        // past the first lobe
        double best = 0.0;
        for (int k = lag; k < maxLag; ++k) best = juce::jmax (best, acf[(size_t) k].real() / (1.0 - (double) k / M));
        int found = 0;
        for (int k = lag + 1; k < maxLag - 1 && found == 0; ++k)
        {
            const double v = acf[(size_t) k].real() / (1.0 - (double) k / M);
            if (v >= 0.92 * best && v >= acf[(size_t) k - 1].real() / (1.0 - (double) (k - 1) / M)
                                 && v >= acf[(size_t) k + 1].real() / (1.0 - (double) (k + 1) / M))
                found = k;
        }
        if (found > 0 && acf[0].real() > 0.0)
        {
            const double y0 = acf[(size_t) found - 1].real(), y1 = acf[(size_t) found].real(), y2 = acf[(size_t) found + 1].real();
            const double shift = (y0 - 2.0 * y1 + y2) != 0.0 ? 0.5 * (y0 - y2) / (y0 - 2.0 * y1 + y2) : 0.0;
            const double freq = kRate / ((double) found + shift);
            offset = 12.0 * std::log2 (freq / (440.0 * std::exp2 ((root - 69) / 12.0)));
            clarity = best / acf[0].real();
        }
    }

    Measured m;
    m.finite = measure (l, r).finite;                   // the held note and all of its tail
    m.root = root; m.hold = hold; m.speak = speak; m.tail = tail; m.balance = balance; m.dc = dc;
    m.centre = centre; m.offset = offset; m.clarity = clarity; m.rms = rms;
    m.fade = fade; m.centreStart = centreStart; m.centreEnd = centreEnd; m.ring = ring;
    return m;
}

// =============================================================================================
namespace
{
    // How long a note of this sound takes to reach its peak, in seconds, by its envelopes: the
    // longest delay, attack and hold of the amp envelope and of every other envelope that a route
    // puts to use.
    double arrival (const Sound& sound)
    {
        using namespace cno;
        double longest = 0.0;
        for (int e = 0; e < kNumEnvs; ++e)
        {
            bool used = e == 0;
            for (int i = 0; i < sound.patch.matrix.count; ++i)
                used = used || sound.patch.matrix.c[i].source == ModSrc::Env1 + e || sound.patch.matrix.c[i].via == ModSrc::Env1 + e;
            if (used)
                longest = juce::jmax (longest, (double) sound.values[envParam (e, EnvP::Delay)] + (double) sound.values[envParam (e, EnvP::Attack)]
                                                 + (double) sound.values[envParam (e, EnvP::Hold)]);
        }
        return longest;
    }

    // The same for a rise that an LFO makes instead of an envelope: an LFO that begins with the
    // note (Trigger, One Shot) and comes in late or fades in, or that runs once from its start to
    // its end (One Shot, with the swell shape say), routed to a level, a cutoff or anything else
    // that is not an oscillator's pitch. A late vibrato is left out on purpose: it changes no
    // level, fourteen of the bank's leads have one, and playing those held as well would set
    // them 0.5 to 2 dB lower than the bank does.
    double lfoArrival (const Sound& sound)
    {
        using namespace cno;
        double longest = 0.0;
        for (int l = 0; l < kNumLfos; ++l)
        {
            const int mode = juce::roundToInt (sound.values[lfoParam (l, LfoP::Mode)]);
            if (mode == LfoMode::Free)              // (runs on across notes, and has no delay or fade)
                continue;
            bool used = false;
            for (int i = 0; i < sound.patch.matrix.count; ++i)
            {
                const auto& c = sound.patch.matrix.c[i];
                const int inOsc = c.dest >= pid::OscBase && c.dest < pid::OscBase + kNumOscs * OscP::Count ? (c.dest - pid::OscBase) % OscP::Count : -1;
                const bool pitch = inOsc == OscP::Octave || inOsc == OscP::Semi || inOsc == OscP::Fine || inOsc == OscP::Coarse;
                used = used || (! pitch && (c.source == ModSrc::Lfo1 + l || c.via == ModSrc::Lfo1 + l));
            }
            if (! used)
                continue;
            // (the audition plays at 120 bpm)
            const double once = sound.values[lfoParam (l, LfoP::Sync)] > 0.5f
                                    ? divisionBeats (juce::roundToInt (sound.values[lfoParam (l, LfoP::Div)])) * 60.0 / 120.0
                                    : 1.0 / juce::jmax (0.01, (double) sound.values[lfoParam (l, LfoP::Rate)]);
            longest = juce::jmax (longest, (double) sound.values[lfoParam (l, LfoP::Delay)] + (double) sound.values[lfoParam (l, LfoP::Fade)],
                                  mode == LfoMode::OneShot ? once : 0.0);
        }
        return longest;
    }
}

double slowStart (const Sound& sound)
{
    const double longest = arrival (sound);
    return longest > 3.5 ? juce::jmin (longest + 0.5, 30.0) : 0.0;
}

Heard hear (Player& player, Sound& sound)
{
    Heard h;
    if (! player.load (sound))
        return h;
    h.played = true;

    const float targetLoud = juce::Decibels::decibelsToGain (kTargetLoudness);
    const float targetPeak = juce::Decibels::decibelsToGain (kTargetPeak);
    const auto gainFor = [&] (const Audition& x) { return juce::jmin (targetLoud / x.loud, targetPeak / x.peak); };

    player.setParam (cno::pid::MasterVolume, 0.0f);
    player.setParam (cno::pid::LimiterOn, 0.0f);
    const juce::String& category = sound.patch.category;
    const double slow = slowStart (sound);
    Audition a = audition (player, category, slow);

    // A sound of a category played in short notes that takes longer than a tenth of a second to
    // arrive (a swell filed under Chords or Lead) is still rising when those notes are let go: on
    // them alone it measured quiet and was set loud, and played held, as a swell is, it came out up
    // to 13 dB over the target. It is played with held notes as well, and the louder counts. The
    // bank's own levelling plays its category's phrase alone, and is not changed by this.
    // The rise may be an LFO's (lfoArrival). And a sound that has not begun at all when the short
    // notes are let go (an envelope delay of half a second) is silent on them: the held notes are
    // played then too, and it is silent only if they are.
    if (const double rise = juce::jmax (arrival (sound), lfoArrival (sound)); ! playedHeld (category) && slow <= 0.0 && rise > 0.1 && a.finite
                                                                               && ! player.stopping())
    {
        const Audition held = audition (player, category, juce::jmin (rise + 0.5, 30.0));    // (30 s: the longest slowStart holds one, too)
        if (! held.finite)
            a.finite = false;
        else if (held.loud >= 1.0e-4f && (a.loud < 1.0e-4f || gainFor (held) < gainFor (a)))
            a = held;
    }

    h.finite = a.finite;
    h.silent = ! a.finite || a.loud < 1.0e-4f;
    h.stopped = player.stopping();
    if (h.silent || h.stopped)
        return h;

    const float wanted = juce::Decibels::gainToDecibels (gainFor (a));
    const float master = std::round (juce::jlimit (-24.0f, cno::paramInfo (cno::pid::MasterVolume).max, wanted) * 10.0f) / 10.0f;
    sound.values[cno::pid::MasterVolume] = master;
    h.loudDb = juce::Decibels::gainToDecibels (a.loud) + master;
    h.peakDb = juce::Decibels::gainToDecibels (a.peak) + master;

    if (! player.load (sound))
    {
        h.played = false;
        return h;
    }
    const Measured m = measureNote (player, sound.patch.category, -1);
    h.stopped = player.stopping();
    if (! m.finite)
    {
        // It breaks later than the levelling pass reached (late in a long tail, say): it fails as
        // a sound that breaks at once does, and none of its figures are given.
        h.finite = false;
        h.silent = true;
        return h;
    }
    h.speakMs = m.speak * 1000.0;
    h.tailSeconds = m.tail;
    h.ringSeconds = m.ring;
    h.centreHz = m.centre;
    h.startHz = m.centreStart;
    h.endHz = m.centreEnd;
    h.root = m.root;
    h.heldSeconds = m.hold;
    h.heldDb = m.fade;
    h.pitchOffset = m.offset;
    h.clarity = m.clarity;
    return h;
}

juce::String tooQuiet (const Heard& heard, const Sound& sound)
{
    if (! heard.played || ! heard.finite || heard.silent || heard.stopped)
        return {};
    const float top = cno::paramInfo (cno::pid::MasterVolume).max;
    if (sound.values[cno::pid::MasterVolume] < top - 0.05f)
        return {};
    const float room = juce::jmin (kTargetLoudness - heard.loudDb, kTargetPeak - heard.peakDb);
    if (room < kTooQuietDb)
        return {};
    return "it plays " + juce::String (juce::roundToInt (room)) + " dB quieter than the other sounds even with the overall level as "
           "high as it goes, so next to them it is hardly heard. Its sources are too quiet, filtered away or over too soon: raise "
           "the levels of the sources that play, open the filter or widen a narrow band-pass (high resonance on a band-pass throws "
           "most of the sound away), let a note that is over almost at once last a little longer, or add drive";
}

} // namespace cnoidal::assist
