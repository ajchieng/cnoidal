// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Voice.h"

namespace cno
{

namespace
{
    inline int toInt (float x) noexcept { return (int) std::lround (x); }
    inline bool isOn (float x) noexcept { return x > 0.5f; }
}

// ---------------------------------------------------------------------------------------------
void Voice::prepare (float rate, float* combMemory, int combSize, int oversample) noexcept
{
    engineRate = rate;
    for (int o = 0; o < kNumOscs; ++o)
    {
        wt[o].prepare (rate);
        smp[o].prepare (rate);
        grn[o].prepare (rate);
    }
    sub.prepare (rate);
    noise.prepare (rate, oversample);
    for (int f = 0; f < kNumFilters; ++f)
        flt[f].prepare (rate, combMemory != nullptr ? combMemory + (size_t) (2 * f) * (size_t) combSize : nullptr,
                        combMemory != nullptr ? combMemory + (size_t) (2 * f + 1) * (size_t) combSize : nullptr, combSize);
    for (auto& v : val) v = 0.0f;
    reset();
}

void Voice::reset() noexcept
{
    active = held = pedal = killing = endAfterRender = false;
    aheadPos = aheadLeft = 0;
    finished = false;
    for (auto& e : env) e.reset();
    ampL = ampR = ampTargetL = ampTargetR = 0.0f;
    killGain = 1.0f;
    for (auto& r : raw) std::fill (r, r + kMaxEngineBlock, 0.0f);
}

// ---------------------------------------------------------------------------------------------
void Voice::start (const VoiceContext& ctx, int note, float vel, int channel, float glideFromPitch,
                   float glideSeconds, uint32_t seed, uint64_t age) noexcept
{
    noteNumber = clampi (note, 0, 127);
    midiChannel = channel & 15;
    velocity = clamp01 (vel);
    startAge = age;
    held = true; pedal = false; killing = false; endAfterRender = false;
    aheadPos = aheadLeft = 0;                            // a retriggered voice drops what it had rendered ahead
    finished = false;
    killGain = 1.0f;
    polyPressure = 0.0f;
    ctrlFresh = true; mixFresh = true;

    rng.seed (seed);
    random = rng.uni();

    std::memcpy (val, ctx.baseValue, sizeof (val));

    targetPitch = ctx.tuning[noteNumber];
    if (glideFromPitch >= 0.0f && glideSeconds > 0.0005f && std::abs (glideFromPitch - targetPitch) > 0.001f)
    {
        glidePitch = glideFromPitch;
        glideRate = std::abs (targetPitch - glideFromPitch) / glideSeconds;
    }
    else
    {
        glidePitch = targetPitch;
        glideRate = 0.0f;
    }
    pitchNow = glidePitch;

    for (auto& e : env) { e.reset(); e.noteOn(); }
    for (int l = 0; l < kNumLfos; ++l)
        lfo[l].trigger (val[lfoParam (l, LfoP::Phase)], rng.nextU32());
    triggerSeqs (ctx, true);

    for (int o = 0; o < kNumOscs; ++o)
    {
        wt[o].noteOn (val[oscParam (o, OscP::Phase)], val[oscParam (o, OscP::PhaseRand)], rng.nextU32());
        smp[o].noteOn (rng.nextU32());
        grn[o].noteOn (rng.nextU32());
    }
    sub.noteOn();
    noise.noteOn (rng.nextU32());

    for (int f = 0; f < kNumFilters; ++f) { flt[f].reset(); fltWasOn[f] = false; fltFade[f] = 0.0f; }
    for (auto& g : srcFade) g = 0.0f;
    for (auto& r : raw) std::fill (r, r + kMaxEngineBlock, 0.0f);

    ampL = ampR = ampTargetL = ampTargetR = 0.0f;
    rampLeft = 1;
    active = true;
}

void Voice::changeNote (const VoiceContext& ctx, int note, float vel, int channel, bool retrigger, float glideSeconds) noexcept
{
    noteNumber = clampi (note, 0, 127);
    midiChannel = channel & 15;
    targetPitch = ctx.tuning[noteNumber];
    held = true; pedal = false;
    endAfterRender = false;

    if (glideSeconds > 0.0005f && std::abs (targetPitch - glidePitch) > 0.001f)
        glideRate = std::abs (targetPitch - glidePitch) / glideSeconds;
    else
    {
        glidePitch = targetPitch;
        glideRate = 0.0f;
    }

    if (retrigger)
    {
        finished = false;                                     // its release had just run out: it is not retired after all
        velocity = clamp01 (vel);
        random = rng.uni();
        for (auto& e : env) e.noteOn();
        for (int l = 0; l < kNumLfos; ++l)
            if (toInt (val[lfoParam (l, LfoP::Mode)]) != LfoMode::Free)
                lfo[l].trigger (val[lfoParam (l, LfoP::Phase)], rng.nextU32());
        triggerSeqs (ctx, false);
        for (int o = 0; o < kNumOscs; ++o)                    // one-shot samples start again
            if (oscType[o] == OscType::Sample && smpSet[o].loopMode == LoopMode::OneShot)
                smp[o].noteOn (rng.nextU32());
    }
}

// Starts the sequencers again for a new note. Per Note mode keeps one seed for every note, so a
// step's chance comes out the same each time that step comes round; the others take the seed
// shared by the notes that start together, so a chord moves as one.
void Voice::triggerSeqs (const VoiceContext& ctx, bool all) noexcept
{
    noteStep = ctx.seqNoteStep;
    for (int q = 0; q < kNumSeqs; ++q)
    {
        const int mode = toInt (val[seqParam (q, SeqP::Mode)]);
        if (! all && mode == SeqMode::Free)
            continue;
        seq[q].trigger (mode == SeqMode::PerNote ? ctx.seqFixedSeed[q] : ctx.seqSeed + (uint32_t) q * 0x9E3779B9u);
    }
}

void Voice::release() noexcept
{
    held = false; pedal = false;
    for (auto& e : env) e.noteOff();
}

void Voice::takeResources (const Resources* res) noexcept
{
    for (int o = 0; o < kNumOscs; ++o)
    {
        wtSet[o].table = res != nullptr ? res->table[o].get() : nullptr;
        smpSet[o].sample = grnSet[o].sample = res != nullptr ? res->sample[o].get() : nullptr;
    }
}

float Voice::oscDisplayPos (int o) const noexcept
{
    switch (oscType[o])
    {
        case OscType::Sample:   return smp[o].displayPosition();
        case OscType::Granular: return grn[o].displayPosition();
        default:                return wt[o].displayPhase();
    }
}

// ---------------------------------------------------------------------------------------------
void Voice::control (const VoiceContext& ctx, int samplesUntilNextTick, float tickShare) noexcept
{
    if (! active)
        return;

    const float dt = ctx.tickSeconds * tickShare;
    const float* bv = ctx.baseValue;

    // ---- envelopes and LFOs run on last tick's (modulated) settings ----
    for (int e = 0; e < kNumEnvs; ++e)
    {
        const float* p = val + envParam (e, 0);
        const Envelope::Settings s { p[EnvP::Delay], p[EnvP::Attack], p[EnvP::Hold], p[EnvP::Decay], p[EnvP::Sustain],
                                     p[EnvP::Release], p[EnvP::AtkCurve], p[EnvP::DecCurve], p[EnvP::RelCurve] };
        src.set (ModSrc::Env1 + e, env[e].advance (s, dt));
    }

    for (int l = 0; l < kNumLfos; ++l)
    {
        const float* p = val + lfoParam (l, 0);
        const int mode = toInt (p[LfoP::Mode]);
        if (mode == LfoMode::Free)
        {
            src.set (ModSrc::Lfo1 + l, ctx.freeLfo[l].out);
            continue;
        }
        float rate = p[LfoP::Rate];
        if (isOn (p[LfoP::Sync]))
        {
            // tempo-locked; modulating the rate parameter still speeds it up or slows it down
            const float baseRate = bv[lfoParam (l, LfoP::Rate)];
            rate = ctx.bpm / (60.0f * (float) divisionBeats (toInt (p[LfoP::Div]))) * (rate / std::max (baseRate, 1.0e-4f));
        }
        const float out = lfo[l].advance (ctx.lfoShape[l], toInt (p[LfoP::Type]), mode, rate, dt,
                                          p[LfoP::Delay], p[LfoP::Fade], p[LfoP::Smooth]);
        src.setFaded (ModSrc::Lfo1 + l, out, lfo[l].fade);
    }

    for (int q = 0; q < kNumSeqs; ++q)
    {
        const float* p = val + seqParam (q, 0);
        SeqSettings s;
        s.steps = toInt (p[SeqP::Steps]);
        s.mode  = toInt (p[SeqP::Mode]);
        s.dir   = toInt (p[SeqP::Dir]);
        s.start = toInt (p[SeqP::Start]) - 1;
        s.glide = p[SeqP::Glide];
        s.swing = p[SeqP::Swing];

        if (s.mode == SeqMode::Free)
        {
            src.setBipolar (ModSrc::Seq1 + q, ctx.freeSeq[q].out);
            continue;
        }
        if (s.mode == SeqMode::PerNote)
        {
            src.setBipolar (ModSrc::Seq1 + q, seq[q].hold (noteStep, ctx.seqPattern[q], s));
            continue;
        }
        float rate = p[SeqP::Rate];
        if (isOn (p[SeqP::Sync]))
        {
            const float baseRate = bv[seqParam (q, SeqP::Rate)];
            rate = ctx.bpm / (60.0f * (float) divisionBeats (toInt (p[SeqP::Div]))) * (rate / std::max (baseRate, 1.0e-4f));
        }
        src.setBipolar (ModSrc::Seq1 + q, seq[q].evaluate (seq[q].pos, true, ctx.seqPattern[q], s));
        seq[q].pos += (double) rate * dt;
    }

    // ---- performance controllers ----
    const ChannelState& g = *ctx.global;
    const ChannelState& c = ctx.channel[midiChannel];
    const float bendTarget  = ctx.mpe ? c.bend : 0.0f;
    const float pressTarget = std::max ({ g.pressure, ctx.mpe ? c.pressure : 0.0f, polyPressure });
    const float slideTarget = ctx.mpe ? c.slide : g.slide;
    if (ctrlFresh)
    {
        noteBend = bendTarget; pressure = pressTarget; slide = slideTarget;
        ctrlFresh = false;
    }
    else
    {
        noteBend += (bendTarget - noteBend) * ctx.ctrlSmooth;
        pressure += (pressTarget - pressure) * ctx.ctrlSmooth;
        slide    += (slideTarget - slide) * ctx.ctrlSmooth;
    }

    // ---- glide ----
    // (A key a new tuning has left out keeps the pitch it had: what the table holds for it is only
    // a placeholder, its twelve-step pitch, which a note ending there used to jump to.)
    if (ctx.silent == nullptr || ! ctx.silent[noteNumber])
        targetPitch = ctx.tuning[noteNumber];
    if (glideRate > 0.0f)
    {
        const float step = glideRate * dt;
        if (std::abs (targetPitch - glidePitch) <= step) { glidePitch = targetPitch; glideRate = 0.0f; }
        else glidePitch += targetPitch > glidePitch ? step : -step;
    }
    else glidePitch = targetPitch;

    for (int m = 0; m < kNumMacros; ++m) src.set (ModSrc::Macro1 + m, ctx.macro[m]);
    src.set (ModSrc::Velocity, velocity);
    src.setBipolar (ModSrc::KeyTrack, clamp ((glidePitch - 60.0f) * (1.0f / 60.0f), -1.0f, 1.0f));
    src.set (ModSrc::ModWheel, ctx.modWheel);
    src.set (ModSrc::Aftertouch, pressure);
    src.setBipolar (ModSrc::PitchBend, clamp (ctx.globalBend + noteBend, -1.0f, 1.0f));
    src.set (ModSrc::Random, random);
    src.set (ModSrc::Slide, slide);

    // ---- this voice's parameter values ----
    std::memcpy (val, bv, sizeof (val));
    ctx.plan->apply (src, ctx.baseNorm, ctx.info, val);

    const float pitch = glidePitch + ctx.bendSemis + noteBend * ctx.mpeBendSemis
                      + val[pid::MasterTune] * 0.01f + val[pid::Transpose];
    pitchNow = pitch;
    const float maxFreq = engineRate * 0.49f;

    // ---- oscillators ----
    bool xmodOn[kNumOscs];
    float oscHz[kNumOscs] {};
    for (int o = 0; o < kNumOscs; ++o)
    {
        const float* p = val + oscParam (o, 0);
        oscOn[o] = isOn (p[OscP::On]);
        if (oscOn[o] || srcFade[o] <= 0.0f)                  // (one switched off plays on as it was while it fades out: see renderAhead)
            oscType[o] = toInt (p[OscP::Type]);
        oscXmodMode[o] = toInt (p[OscP::XmodMode]);
        oscXmodSrc[o] = clampi (toInt (p[OscP::XmodSrc]), 0, kNumRaw - 1);
        oscXmod[o] = clamp01 (p[OscP::Xmod]);
        xmodOn[o] = oscOn[o] && oscXmodMode[o] != XmodMode::Off && oscXmod[o] > 0.0f;
        bal[o] = clamp01 (p[OscP::FilterBal]);
        oscDirect[o] = isOn (p[OscP::Direct]);
        if (! oscOn[o])
        {
            if (srcFade[o] > 0.0f)                           // ... but on the wavetables and samples there are now
            {
                wtSet[o].table = ctx.res != nullptr ? ctx.res->table[o].get() : nullptr;
                smpSet[o].sample = grnSet[o].sample = ctx.res != nullptr ? ctx.res->sample[o].get() : nullptr;
                oscHz[o] = oscFadeHz[o];
            }
            continue;
        }

        const float oscPitch = (isOn (p[OscP::KeyTrack]) ? pitch : 60.0f)
                             + p[OscP::Octave] * 12.0f + p[OscP::Semi] + p[OscP::Fine] * 0.01f + p[OscP::Coarse];
        oscHz[o] = oscFadeHz[o] = clamp (midiToHz (oscPitch), 0.01f, maxFreq);
        const float level = p[OscP::Level] * p[OscP::Level];
        const int voices = clampi (toInt (p[OscP::UniVoices]), 1, kMaxUnison);

        switch (oscType[o])
        {
            case OscType::Sample:
            {
                auto& s = smpSet[o];
                s.sample = ctx.res != nullptr ? ctx.res->sample[o].get() : nullptr;
                s.ratio = std::exp2 ((oscPitch - p[OscP::SmpRoot]) * (1.0f / 12.0f));
                s.start = p[OscP::Pos];
                s.loopMode = toInt (p[OscP::SmpLoop]);
                s.loopStart = p[OscP::SmpLoopStart]; s.loopEnd = p[OscP::SmpLoopEnd]; s.xfade = p[OscP::SmpXfade];
                s.reverse = isOn (p[OscP::SmpReverse]);
                s.voices = voices; s.detune = p[OscP::UniDetune]; s.blend = p[OscP::UniBlend]; s.width = p[OscP::UniWidth];
                s.level = level; s.pan = p[OscP::Pan];
                break;
            }
            case OscType::Granular:
            {
                auto& s = grnSet[o];
                s.sample = ctx.res != nullptr ? ctx.res->sample[o].get() : nullptr;
                s.ratio = std::exp2 ((oscPitch - p[OscP::SmpRoot]) * (1.0f / 12.0f));
                s.position = p[OscP::Pos];
                s.size = p[OscP::GrnSize]; s.density = p[OscP::GrnDensity]; s.spray = p[OscP::GrnSpray];
                s.pitchRand = p[OscP::GrnPitchRand]; s.speed = p[OscP::GrnSpeed]; s.shape = p[OscP::GrnShape];
                s.width = p[OscP::GrnWidth]; s.reverse = p[OscP::GrnReverse];
                s.detune = voices > 1 ? p[OscP::UniDetune] : 0.0f;
                s.level = level; s.pan = p[OscP::Pan];
                break;
            }
            default:
            {
                auto& s = wtSet[o];
                s.table = ctx.res != nullptr ? ctx.res->table[o].get() : nullptr;
                s.freq = oscHz[o];
                s.pos = p[OscP::Pos];
                s.warpMode = toInt (p[OscP::WarpMode]); s.warp = p[OscP::Warp];
                s.xmodMode = oscXmodMode[o]; s.xmod = oscXmod[o];
                s.voices = voices; s.detune = p[OscP::UniDetune]; s.blend = p[OscP::UniBlend]; s.width = p[OscP::UniWidth];
                s.level = level; s.pan = p[OscP::Pan];
                break;
            }
        }
    }

    // Render order: a modulator before the oscillator it modulates, unless that would be a loop
    // (then the later one hears the earlier one's previous block).
    {
        int dep[kNumOscs];
        for (int o = 0; o < kNumOscs; ++o)
        {
            const int s = oscXmodSrc[o];
            dep[o] = (xmodOn[o] && s < kNumOscs && s != o && (oscOn[s] || srcFade[s] > 0.0f)) ? s : -1;
        }
        bool placed[kNumOscs] {};
        int n = 0;
        for (int pass = 0; pass < kNumOscs; ++pass)
            for (int o = 0; o < kNumOscs; ++o)
                if (! placed[o] && (dep[o] < 0 || placed[dep[o]])) { order[n++] = o; placed[o] = true; }
        for (int o = 0; o < kNumOscs; ++o)
            if (! placed[o]) order[n++] = o;
    }

    // ---- sub and noise ----
    subOn = isOn (val[pid::SubOn]);
    if (subOn)
    {
        subShape = toInt (val[pid::SubShape]);
        subFreq = clamp (midiToHz (pitch + 12.0f * val[pid::SubOctave]), 0.01f, maxFreq);
        subLevel = val[pid::SubLevel] * val[pid::SubLevel];
        subPan = val[pid::SubPan];
        subDirect = isOn (val[pid::SubDirect]);
    }
    bal[RawSub] = clamp01 (val[pid::SubFilterBal]);

    // A phase-modulated wavetable keeps fewer harmonics the higher its modulator is pitched, so
    // it is told where the modulator sits. Noise has no pitch.
    for (int o = 0; o < kNumOscs; ++o)
    {
        const int from = oscXmodSrc[o];
        wtSet[o].xmodFreq = from < kNumOscs ? oscHz[from] : (from == RawSub && (subOn || srcFade[RawSub] > 0.0f) ? subFreq : 0.0f);
    }

    noiseOn = isOn (val[pid::NoiseOn]);
    if (noiseOn)
    {
        noiseType = toInt (val[pid::NoiseType]);
        noiseLevel = val[pid::NoiseLevel] * val[pid::NoiseLevel];
        noisePan = val[pid::NoisePan];
        noiseColor = val[pid::NoiseColor];
        noiseWidth = val[pid::NoiseWidth];
        noiseDirect = isOn (val[pid::NoiseDirect]);
    }
    bal[RawNoise] = clamp01 (val[pid::NoiseFilterBal]);

    // ---- filters ----
    for (int f = 0; f < kNumFilters; ++f)
    {
        const float* p = val + filterParam (f, 0);
        fltOn[f] = isOn (p[FltP::On]);
        if (! fltOn[f])
            continue;
        auto& s = fltSet[f];
        s.type = clampi (toInt (p[FltP::Type]), 0, FilterType::Count - 1);
        const float track = p[FltP::KeyTrack];
        const float cutoff = track != 0.0f ? p[FltP::Cutoff] * std::exp2 ((pitch - 60.0f) * (1.0f / 12.0f) * track) : p[FltP::Cutoff];
        s.cutoff = clamp (cutoff, 16.0f, std::min (21000.0f, engineRate * 0.45f));
        s.res = p[FltP::Res]; s.drive = p[FltP::Drive]; s.morph = p[FltP::Morph];
        fltMix[f] = clamp01 (p[FltP::Mix]);
        const float gain = p[FltP::Level] == 0.0f ? 1.0f : dbToGain (p[FltP::Level]);
        float pl = 1.0f, pr = 1.0f;
        if (p[FltP::Pan] != 0.0f) panGains (p[FltP::Pan], pl, pr);
        fltGL[f] = gain * pl; fltGR[f] = gain * pr;
    }
    routing = clamp01 (val[pid::FilterRouting]);

    // ---- amplifier ----
    const float velGain = lerp (1.0f, velocity * velocity, clamp01 (val[pid::VelSens]));
    float amp = env[0].level() * velGain * val[pid::AmpLevel] * val[pid::AmpLevel] * kVoiceGain;

    if (killing)
    {
        killGain -= dt / 0.004f;
        if (killGain <= 0.0f) { killGain = 0.0f; endAfterRender = true; }
        amp *= killGain;
    }
    if (! env[0].isActive())
    {
        amp = 0.0f;
        endAfterRender = true;
    }

    float pl = 1.0f, pr = 1.0f;
    if (val[pid::VoicePan] != 0.0f) panGains (val[pid::VoicePan], pl, pr);
    ampTargetL = amp * pl;
    ampTargetR = amp * pr;
    rampLeft = std::max (1, samplesUntilNextTick);
}

// ---------------------------------------------------------------------------------------------
// The first time any part of a control tick is asked for, the voice renders all the way to the
// end of that tick and then hands the audio out piece by piece. The ramps inside a tick therefore
// always span the whole tick, however the host's blocks and incoming events cut it up, and the
// sound does not depend on the host's buffer size.
//
// A control tick can also start early (new wavetables or samples arrived), while audio rendered
// for the tick before is still waiting here. That audio is played out first and the rest of the
// request is rendered for the new tick, so the voice always delivers every sample asked for.
void Voice::render (float* mixL, float* mixR, int n, int tickRemaining) noexcept
{
    while (active && n > 0)
    {
        if (aheadLeft <= 0)
        {
            aheadLeft = clampi (tickRemaining, n, kMaxEngineBlock);
            aheadPos = 0;
            std::fill (aheadL, aheadL + aheadLeft, 0.0f);
            std::fill (aheadR, aheadR + aheadLeft, 0.0f);
            renderAhead (aheadL, aheadR, aheadLeft);
        }

        const int take = std::min (n, aheadLeft);
        const float* l = aheadL + aheadPos;
        const float* r = aheadR + aheadPos;
        for (int i = 0; i < take; ++i) { mixL[i] += l[i]; mixR[i] += r[i]; }
        aheadPos += take;
        aheadLeft -= take;
        mixL += take; mixR += take;
        n -= take;
        tickRemaining -= take;

        if (aheadLeft <= 0 && finished)
            active = false;
    }
}

// What was rendered ahead for this tick and has not been played yet comes first, then the voice
// plays on as it is, fading out.
int Voice::renderTail (float* tailL, float* tailR, int at, int mask, int fadeSamples) noexcept
{
    if (! active)
        return 0;
    int k = 0;
    for (; k < aheadLeft; ++k)
    {
        tailL[(at + k) & mask] += aheadL[aheadPos + k];
        tailR[(at + k) & mask] += aheadR[aheadPos + k];
    }
    aheadPos += aheadLeft;
    aheadLeft = 0;
    if (finished || (ampL == 0.0f && ampR == 0.0f))
        return k;

    const int total = std::max (1, fadeSamples);
    ampTargetL = ampTargetR = 0.0f;
    rampLeft = total;
    float l[kMaxEngineBlock], r[kMaxEngineBlock];
    for (int done = 0; done < total;)
    {
        const int n = std::min (kMaxEngineBlock, total - done);
        std::fill (l, l + n, 0.0f);
        std::fill (r, r + n, 0.0f);
        renderAhead (l, r, n);
        for (int i = 0; i < n; ++i)
        {
            tailL[(at + k + i) & mask] += l[i];
            tailR[(at + k + i) & mask] += r[i];
        }
        done += n;
        k += n;
    }
    return k;
}

void Voice::renderAhead (float* mixL, float* mixR, int n) noexcept
{

    float b1L[kMaxEngineBlock], b1R[kMaxEngineBlock], b2L[kMaxEngineBlock], b2R[kMaxEngineBlock];
    float dL[kMaxEngineBlock], dR[kMaxEngineBlock], tL[kMaxEngineBlock], tR[kMaxEngineBlock];
    std::fill (b1L, b1L + n, 0.0f); std::fill (b1R, b1R + n, 0.0f);
    std::fill (b2L, b2L + n, 0.0f); std::fill (b2R, b2R + n, 0.0f);
    std::fill (dL, dL + n, 0.0f);   std::fill (dR, dR + n, 0.0f);

    const float inv = 1.0f / (float) n;

    // Sends a source to the two filter inputs according to its balance, or straight to the output.
    auto route = [&] (int index, bool direct) noexcept
    {
        const float target = bal[index];
        float b = mixFresh ? target : balPrev[index];
        balPrev[index] = target;
        const float to = direct ? 1.0f : 0.0f;
        float w = mixFresh ? to : directPrev[index];
        if (w == to)
            directPrev[index] = to;

        if (w != to)
        {
            // DIRECT switched: the source moves from the filters to the output (or back) over
            // 5 ms, not in one sample, which clicked whenever the filters changed the sound.
            const float step = (to > w ? 1.0f : -1.0f) / (0.005f * engineRate), db = (target - b) * inv;
            for (int i = 0; i < n; ++i)
            {
                w = step > 0.0f ? std::min (to, w + step) : std::max (to, w + step);
                b += db;
                const float f1 = (1.0f - w) * (1.0f - b), f2 = (1.0f - w) * b;
                dL[i] += tL[i] * w;   dR[i] += tR[i] * w;
                b1L[i] += tL[i] * f1; b1R[i] += tR[i] * f1;
                b2L[i] += tL[i] * f2; b2R[i] += tR[i] * f2;
            }
            directPrev[index] = w;
        }
        else if (direct)
        {
            for (int i = 0; i < n; ++i) { dL[i] += tL[i]; dR[i] += tR[i]; }
        }
        else if (b == target && b <= 0.0f)
        {
            for (int i = 0; i < n; ++i) { b1L[i] += tL[i]; b1R[i] += tR[i]; }
        }
        else if (b == target && b >= 1.0f)
        {
            for (int i = 0; i < n; ++i) { b2L[i] += tL[i]; b2R[i] += tR[i]; }
        }
        else
        {
            const float db = (target - b) * inv;
            for (int i = 0; i < n; ++i)
            {
                b += db;
                b1L[i] += tL[i] * (1.0f - b); b1R[i] += tR[i] * (1.0f - b);
                b2L[i] += tL[i] * b;          b2R[i] += tR[i] * b;
            }
        }
    };

    // ON switched while the note sounds: the source fades in or out over 5 ms, as for DIRECT, and
    // does not step within a sample. Switched off, it plays on as it was until it has gone; switched
    // on, it comes in from nothing (it used to come back at once, at the level it had left at).
    bool on[kNumRaw], live[kNumRaw];
    for (int o = 0; o < kNumOscs; ++o) on[o] = oscOn[o];
    on[RawSub] = subOn;
    on[RawNoise] = noiseOn;
    for (int i = 0; i < kNumRaw; ++i)
        live[i] = on[i] || (! mixFresh && srcFade[i] > 0.0f);

    auto fadeSource = [&] (int index) noexcept
    {
        const float to = on[index] ? 1.0f : 0.0f;
        float g = mixFresh ? to : srcFade[index];
        if (g != to)
        {
            const float step = (to > g ? 1.0f : -1.0f) / (0.005f * engineRate);
            float* m = raw[index];
            for (int i = 0; i < n; ++i)
            {
                g = step > 0.0f ? std::min (to, g + step) : std::max (to, g + step);
                tL[i] *= g; tR[i] *= g; m[i] *= g;
            }
        }
        srcFade[index] = g;
    };
    auto silence = [&] (int index) noexcept
    {
        std::fill (raw[index], raw[index] + n, 0.0f);
        srcFade[index] = 0.0f;
    };

    // ---- sub and noise ----
    if (live[RawSub])
    {
        sub.render (tL, tR, raw[RawSub], n, subShape, subFreq, subLevel, subPan);
        fadeSource (RawSub);
        route (RawSub, subDirect);
    }
    else silence (RawSub);

    if (live[RawNoise])
    {
        noise.render (tL, tR, raw[RawNoise], n, noiseType, noiseLevel, noisePan, noiseColor, noiseWidth);
        fadeSource (RawNoise);
        route (RawNoise, noiseDirect);
    }
    else silence (RawNoise);

    // ---- oscillators ----
    for (int k = 0; k < kNumOscs; ++k)
    {
        const int o = order[k];
        if (! live[o])
        {
            silence (o);
            continue;
        }

        const int xs = oscXmodSrc[o];
        const bool xmod = oscXmodMode[o] != XmodMode::Off && oscXmod[o] > 0.0f;

        if (oscType[o] == OscType::Wavetable)
        {
            // A source that is switched off modulates nothing. For phase modulation the
            // oscillator is told so: it makes room for the modulation by playing fewer of its
            // table's harmonics, and would do that for a modulator that is not there.
            const bool silent = ! live[xs];
            const bool absent = silent && oscXmodMode[o] == XmodMode::FM;

            auto& s = wtSet[o];
            s.selfMod = xmod && xs == o;
            s.xmodSignal = (xmod && xs != o && ! absent) ? raw[xs] : nullptr;
            wt[o].render (tL, tR, raw[o], n, s);
        }
        else
        {
            if (oscType[o] == OscType::Sample) smp[o].render (tL, tR, raw[o], n, smpSet[o]);
            else                               grn[o].render (tL, tR, raw[o], n, grnSet[o]);

            // Amplitude and ring modulation work on any source; phase modulation needs a wavetable.
            // The depth moves across the block, as the wavetable oscillator's does: stepped once a
            // tick, a moving depth buzzed at the tick rate.
            const bool amRm = oscXmodMode[o] == XmodMode::AM || oscXmodMode[o] == XmodMode::RM;
            const float xmTo = (xmod && xs != o && amRm) ? oscXmod[o] : 0.0f;
            float xm = mixFresh ? xmTo : xmodDepthPrev[o];
            xmodDepthPrev[o] = xmTo;
            if ((xm > 0.0f || xmTo > 0.0f) && xs != o && amRm)
            {
                const float* m = raw[xs];
                const float dx = (xmTo - xm) * inv;
                const bool am = oscXmodMode[o] == XmodMode::AM;
                float* r = raw[o];
                for (int i = 0; i < n; ++i)
                {
                    xm += dx;
                    const float gmod = am ? 1.0f - xm * (0.5f - 0.5f * m[i]) : 1.0f - xm * (1.0f - m[i]);
                    tL[i] *= gmod; tR[i] *= gmod; r[i] *= gmod;
                }
            }
        }
        fadeSource (o);
        route (o, oscDirect[o]);
    }

    // ---- filters ----
    // ON switched while the note sounds: the filtered sound fades in or out against the sound
    // going in over 5 ms (it stepped within a sample). Switched off, the filter runs on as it was
    // until it has faded out; switched on, it starts afresh.
    auto runFilter = [&] (int f, float* l, float* r) noexcept
    {
        const float to = fltOn[f] ? 1.0f : 0.0f;
        float w = mixFresh ? to : fltFade[f];
        if (w <= 0.0f && to <= 0.0f) { fltWasOn[f] = false; fltFade[f] = 0.0f; return; }

        const bool first = ! fltWasOn[f];
        if (first) { flt[f].reset(); fltWasOn[f] = true; }

        float mx = (first || mixFresh) ? fltMix[f] : fltMixPrev[f];
        float gl = (first || mixFresh) ? fltGL[f] : fltGLPrev[f];
        float gr = (first || mixFresh) ? fltGR[f] : fltGRPrev[f];
        const float dmx = (fltMix[f] - mx) * inv, dgl = (fltGL[f] - gl) * inv, dgr = (fltGR[f] - gr) * inv;
        fltMixPrev[f] = fltMix[f]; fltGLPrev[f] = fltGL[f]; fltGRPrev[f] = fltGR[f];

        const bool fading = w != to;
        const bool blend = mx < 0.999f || fltMix[f] < 0.999f;
        if (blend || fading) { std::copy (l, l + n, tL); std::copy (r, r + n, tR); }

        flt[f].process (l, r, n, fltSet[f]);

        if (fading)
        {
            const float step = (to > w ? 1.0f : -1.0f) / (0.005f * engineRate);
            for (int i = 0; i < n; ++i)
            {
                mx += dmx; gl += dgl; gr += dgr;
                w = step > 0.0f ? std::min (to, w + step) : std::max (to, w + step);
                const float wetL = (tL[i] + mx * (l[i] - tL[i])) * gl, wetR = (tR[i] + mx * (r[i] - tR[i])) * gr;
                l[i] = tL[i] + w * (wetL - tL[i]);
                r[i] = tR[i] + w * (wetR - tR[i]);
            }
            if (w <= 0.0f) fltWasOn[f] = false;
        }
        else if (blend)
        {
            for (int i = 0; i < n; ++i)
            {
                mx += dmx; gl += dgl; gr += dgr;
                l[i] = (tL[i] + mx * (l[i] - tL[i])) * gl;
                r[i] = (tR[i] + mx * (r[i] - tR[i])) * gr;
            }
        }
        else if (gl != 1.0f || gr != 1.0f || dgl != 0.0f || dgr != 0.0f)
        {
            for (int i = 0; i < n; ++i)
            {
                gl += dgl; gr += dgr;
                l[i] *= gl; r[i] *= gr;
            }
        }
        fltFade[f] = w;
    };

    runFilter (0, b1L, b1R);

    // Routing: the serial share of filter 1 feeds filter 2, the rest goes straight to the output.
    {
        float s = mixFresh ? routing : routingPrev;
        const float ds = (routing - s) * inv;
        routingPrev = routing;
        if (s >= 1.0f && ds == 0.0f)
        {
            for (int i = 0; i < n; ++i) { b2L[i] += b1L[i]; b2R[i] += b1R[i]; }
        }
        else
        {
            for (int i = 0; i < n; ++i)
            {
                s += ds;
                b2L[i] += s * b1L[i];          b2R[i] += s * b1R[i];
                dL[i] += (1.0f - s) * b1L[i];  dR[i] += (1.0f - s) * b1R[i];
            }
        }
    }

    runFilter (1, b2L, b2R);

    // ---- amplifier ----
    float gl = ampL, gr = ampR;
    const int ramp = std::max (1, rampLeft);
    const float stepL = (ampTargetL - gl) / (float) ramp, stepR = (ampTargetR - gr) / (float) ramp;
    const int rn = std::min (n, ramp);
    int i = 0;
    for (; i < rn; ++i)
    {
        gl += stepL; gr += stepR;
        mixL[i] += (b2L[i] + dL[i]) * gl;
        mixR[i] += (b2R[i] + dR[i]) * gr;
    }
    if (rn == ramp) { gl = ampTargetL; gr = ampTargetR; }
    for (; i < n; ++i)
    {
        mixL[i] += (b2L[i] + dL[i]) * gl;
        mixR[i] += (b2R[i] + dR[i]) * gr;
    }
    ampL = gl; ampR = gr;
    rampLeft -= n;
    mixFresh = false;

    if (endAfterRender && rampLeft <= 0)
        finished = true;
}

} // namespace cno
