// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Engine.h"

namespace cno
{

namespace
{
    inline int toInt (float x) noexcept { return (int) std::lround (x); }
    inline bool isOn (float x) noexcept { return x > 0.5f; }
}

// ---------------------------------------------------------------------------------------------
Engine::Engine()
{
    info = paramTable().data();
    for (int i = 0; i < kNumParams; ++i)
    {
        lastTarget[i] = target.v[i];
        targetNorm[i] = baseNorm[i] = info[i].toNorm (target.v[i]);
        baseValue[i] = globalVal[i] = target.v[i];
        moving[i] = false;
        movingList[i] = 0;
    }
    for (auto& d : shownDests) d = 0;

    ctx.info = info;
    ctx.baseValue = baseValue;
    ctx.baseNorm = baseNorm;
    ctx.plan = &voicePlan;
    ctx.lfoShape = shapes.shape;
    ctx.freeLfo = freeLfo;
    ctx.seqPattern = shapes.seq;
    ctx.freeSeq = freeSeq;
    for (int q = 0; q < kNumSeqs; ++q)
        ctx.seqFixedSeed[q] = kSeqSeed + (uint32_t) (q + 1) * 7919u;
    ctx.tuning = tuning.pitch;
    ctx.silent = tuning.silent;
    ctx.global = &global;
    ctx.channel = channel;

    for (int l = 0; l < kNumLfos; ++l)
        freeLfo[l].trigger (0.0f, kFreeLfoSeed + (uint32_t) l * 7919u);

    prepare (48000.0);
}

void Engine::prepare (double sampleRate)
{
    sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    maxOs = sr <= 50000.0 ? 4 : (sr <= 100000.0 ? 2 : 1);

    combSize = MultiFilter::combBufferSize ((float) (sr * maxOs));
    combMemory.assign ((size_t) kNumPhysicalVoices * 4u * (size_t) combSize, 0.0f);
    int ring = 64;
    while (ring <= kMaxEngineBlock + (int) std::ceil (kTakeOverFade * sr * maxOs) + 1) ring <<= 1;
    tailL.assign ((size_t) ring, 0.0f);
    tailR.assign ((size_t) ring, 0.0f);
    tailMask = ring - 1;
    tailPos = tailLeft = 0;

    fx.prepare (sr);
    limiter.prepare ((float) sr);

    const float tick = (float) kControlBlock / (float) sr;
    ctx.tickSeconds = tick;
    ctx.ctrlSmooth = 1.0f - std::exp (-tick / 0.005f);
    smoothCoef = 1.0f - std::exp (-tick / 0.008f);
    dcCoef = std::exp (-kTwoPiF * 5.0f / (float) sr);
    osFadeStep = (float) (1.0 / std::max (1.0, 0.005 * sr));     // a QUALITY change fades the voices out over 5 ms

    os = 0;                                              // forces setOversample() on the next block
    setOversample (std::min (maxOs, 1 << clampi (toInt (target.v[pid::Oversample]), 0, 2)));
    paramsFresh = true;
    reset();
}

void Engine::setOversample (int factor) noexcept
{
    factor = clampi (factor, 1, maxOs);
    if (factor == os)
        return;
    os = factor;
    const float rate = (float) (sr * os);
    ctx.engineRate = rate;
    for (int v = 0; v < kNumPhysicalVoices; ++v)
        voices[v].prepare (rate, combMemory.empty() ? nullptr : combMemory.data() + (size_t) v * 4u * (size_t) combSize, combSize, os);
    for (int c = 0; c < 2; ++c) { downA[c].reset(); downB[c].reset(); }
    clearTail();
    monoVoice = -1;
    numActive = 0;
    newest = nullptr;
}

void Engine::clearTail() noexcept
{
    std::fill (tailL.begin(), tailL.end(), 0.0f);
    std::fill (tailR.begin(), tailR.end(), 0.0f);
    tailPos = tailLeft = 0;
}

// QUALITY changes while notes sound. Setting the voices up for the new rate silences them, so
// renderVoices fades them out first, and the notes that were still held (by a key, by the pedal
// or by the arpeggiator) start again here, oldest first. They used to stop dead within a sample,
// and the keys held down stayed silent until pressed again.
void Engine::switchOversample (int factor) noexcept
{
    struct Held { uint64_t age; float velocity; uint8_t note, channel; bool pedal; };
    Held held[kNumPhysicalVoices];
    int n = 0;
    for (const auto& v : voices)
        if (v.isActive() && ! v.isReleased() && ! v.isKilling())
            held[n++] = { v.age(), v.noteVelocity(), (uint8_t) clampi (v.note(), 0, 127), (uint8_t) (v.channel() & 15), v.isSustained() };
    std::sort (held, held + n, [] (const Held& a, const Held& b) { return a.age < b.age; });

    setOversample (factor);

    const float pitchBefore = lastPitch;
    for (int i = 0; i < n; ++i)
    {
        lastPitch = -1.0f;                               // (each starts on its own pitch, not gliding from the one before)
        noteOn (held[i].channel, held[i].note, held[i].velocity, arpOn);
        if (held[i].pedal)
            noteOff (held[i].channel, held[i].note, true);   // still held by the pedal, not the key
    }
    lastPitch = pitchBefore;
}

// With the arpeggiator on, the pedal latches its keys (as HOLD does): from the sample the pedal
// moved at, not from the start of the next chunk.
void Engine::latchArp() noexcept
{
    if (arpOn)
        arp.setHold (isOn (baseValue[pid::ArpHold]) || sustainDown);
}

void Engine::pedalUp() noexcept
{
    if (sustainDown)
        for (auto& v : voices)
            if (v.isActive() && v.isSustained()) v.release();
    sustainDown = false;
}

void Engine::reset() noexcept
{
    for (auto& v : voices) v.reset();
    clearTail();
    fx.reset();
    limiter.prepare ((float) sr);
    for (int c = 0; c < 2; ++c) { downA[c].reset(); downB[c].reset(); }
    arp.reset();
    global = ChannelState();
    for (auto& c : channel) c = ChannelState();
    modWheel = modWheelTarget = bendSmoothed = 0.0f;
    sustainDown = false;
    monoCount = 0; monoVoice = -1;
    numHeld = 0; numActive = 0; newest = nullptr;
    std::memset (keyIsDown, 0, sizeof (keyIsDown));
    lastPitch = -1.0f;
    tickLeft = 0;
    osPending = 0;                                       // (the next block sets up the factor wanted, with nothing to fade)
    osGain = 1.0f;
    masterFresh = true;
    dcIn[0] = dcIn[1] = dcOut[0] = dcOut[1] = 0.0f;

    // parameters that were still gliding arrive at once
    for (int k = 0; k < numMoving; ++k)
    {
        const int i = movingList[k];
        baseNorm[i] = targetNorm[i];
        baseValue[i] = info[i].toValue (baseNorm[i]);
        moving[i] = false;
    }
    numMoving = 0;
    for (int i = 0; i < kNumParams; ++i) globalVal[i] = baseValue[i];
    paramsFresh = true;                                  // ... and so does anything set since the last block

    // start the random sequences and the free-running LFOs over, so that a render which begins
    // with a reset comes out the same every time
    rng.seed (kEngineSeed);
    for (int l = 0; l < kNumLfos; ++l)
    {
        freeLfo[l].trigger (0.0f, kFreeLfoSeed + (uint32_t) l * 7919u);
        lockedPhase[l] = 0.0f;
        lfoAhead[l] = 0.0;
    }
    for (int q = 0; q < kNumSeqs; ++q)
    {
        freeSeq[q].trigger (ctx.seqFixedSeed[q]);
        seqAhead[q] = 0.0;
    }
    lastTickPlaying = false;
    seqRng.seed (kSeqSeed);
    seqNoteCounter = 0;
    seqSeedTick = ~0ull;
}

// ---------------------------------------------------------------------------------------------
void Engine::pullSharedState() noexcept
{
    ModMatrix m;
    if (matrixBox.fetch (m))
    {
        voicePlan.build (m, kModVoice);
        globalPlan.build (m, kModGlobal);
        for (int i = 0; i < numShown; ++i)
            disp.modNorm[shownDests[i]].store (-1.0f, std::memory_order_relaxed);
        numShown = 0;
        displayCountdown = 0;
    }
    shapeBox.fetch (shapes);
    rackBox.fetch (fxRack);
    if (tuningBox.fetch (tuning))
    {
        // A key the new tuning leaves out plays nothing, so a note held on one ends, as if let go
        // (it sounded on, at the key's twelve-step pitch); in Mono or Legato it moves to the newest
        // key still held that the tuning plays, as it does when a key is let go. The rest go on in
        // the new tuning.
        const int mode = toInt (baseValue[pid::VoiceMode]);
        Voice* mono = mode != VoiceMode::Poly ? currentMonoVoice() : nullptr;
        for (auto& v : voices)
        {
            if (! v.isActive() || v.isReleased() || ! tuning.silent[clampi (v.note(), 0, 127)]) continue;
            const int k = &v == mono && v.isHeld() ? monoFallBack() : -1;
            if (k >= 0)
            {
                v.changeNote (ctx, monoStack[k].note, monoStack[k].velocity, monoStack[k].channel, mode == VoiceMode::Mono, baseValue[pid::GlideTime]);
                lastPitch = tuning.pitch[monoStack[k].note];
            }
            else
                v.release();
        }
    }

    // New wavetables or samples: another thread may free the old set from here on, so every voice
    // lets go of its pointers into it now, and a control tick runs before anything else is
    // rendered. (The tick alone was not enough: a block of no samples runs none, and a note in it
    // that took a sounding voice over rendered that voice's fade from the old set, which could
    // be gone by then.)
    const Resources* r = resources.get();
    if (r != ctx.res)
    {
        ctx.res = r;
        for (auto& v : voices) v.takeResources (r);
        tickLeft = 0;
    }
}

void Engine::updateParams() noexcept
{
    for (int i = 0; i < kNumParams; ++i)
    {
        float t = target.v[i];
        if (! std::isfinite (t))                                    // not a number: the last good value stays
            t = std::isfinite (lastTarget[i]) ? lastTarget[i] : info[i].def;
        if (t == lastTarget[i] && ! paramsFresh)
            continue;
        lastTarget[i] = t;
        const float norm = info[i].toNorm (t);

        if ((info[i].flags & kSmooth) != 0 && ! paramsFresh)
        {
            targetNorm[i] = norm;
            if (! moving[i]) { moving[i] = true; movingList[numMoving++] = i; }
        }
        else
        {
            targetNorm[i] = baseNorm[i] = norm;
            baseValue[i] = info[i].toValue (norm);
        }
    }

    if (paramsFresh)
    {
        for (int i = 0; i < kNumParams; ++i) { moving[i] = false; globalVal[i] = baseValue[i]; }
        numMoving = 0;
        paramsFresh = false;
    }

    const int wanted = std::min (maxOs, 1 << clampi (toInt (baseValue[pid::Oversample]), 0, 2));
    if (wanted == os)
        osPending = 0;                                   // (back before the fade was over: the voices fade in again)
    else
    {
        bool sounding = false;
        for (const auto& v : voices) sounding = sounding || v.isActive();
        // (With notes sounding it is always renderVoices that switches, where a control tick
        // begins. Once the fade was over, the switch was made here, at the start of whichever host
        // block came next, so the moment the held notes started again went by the block size.)
        if (sounding) osPending = wanted;                            // renderVoices fades out, then switches
        else          { osPending = 0; switchOversample (wanted); }
    }

    const int mode = toInt (baseValue[pid::VoiceMode]);
    if (mode != lastVoiceMode)
    {
        const int modeBefore = lastVoiceMode;
        lastVoiceMode = mode;
        switchVoiceMode (modeBefore, mode);
    }
}

// MODE changed while keys are held: they go on in the new mode, as they do when QUALITY or ARP is
// switched. (Every note was let go, and the keys held stayed silent until pressed again, also
// between Mono and Legato.) What is sounding was started under the other mode's book-keeping,
// where a key-up in the new mode would not find it, so the book-keeping is made as the new mode
// would have left it.
void Engine::switchVoiceMode (int from, int to) noexcept
{
    const bool wasPoly = from == VoiceMode::Poly, isPoly = to == VoiceMode::Poly;
    if (wasPoly == isPoly)
        return;                                          // Mono to Legato or back: one voice and the same keys behind it either way

    if (arpOn)
    {
        // the arpeggiator's own notes end here, and it plays on in the new mode from its next step
        for (auto& v : voices)
            if (v.isActive() && ! v.isReleased())
                v.release();
        monoCount = 0;
        monoVoice = -1;
        return;
    }

    if (isPoly)
    {
        // The one note sounding goes on as it is. The other keys held, which stood silent behind
        // it, sound now, oldest first, as if pressed.
        const Voice* mono = currentMonoVoice();
        MonoKey waiting[32];
        int n = 0;
        for (int i = 0; i < monoCount; ++i)
            if (mono == nullptr || mono->isReleased() || mono->note() != monoStack[i].note)
                waiting[n++] = monoStack[i];
        monoCount = 0;
        monoVoice = -1;

        const float pitchBefore = lastPitch;
        for (int i = 0; i < n; ++i)
        {
            lastPitch = -1.0f;                           // (each starts on its own pitch, not gliding from the one before)
            noteOn (waiting[i].channel, waiting[i].note, waiting[i].velocity);
        }
        lastPitch = pitchBefore;
        return;
    }

    // From Poly: the newest key still down goes on sounding, on the one voice Mono and Legato
    // play (with none down, the newest note the pedal holds). The other keys down stand behind
    // it, in the order they were pressed, as if they had been played in this mode; their voices,
    // and the others the pedal holds, are let go.
    struct Held { uint64_t age; Voice* voice; };
    Held held[kNumPhysicalVoices];
    int n = 0;
    Voice* keep = nullptr;
    for (auto& v : voices)
    {
        if (! v.isActive() || v.isReleased() || v.isKilling()) continue;
        if (v.isHeld()) held[n++] = { v.age(), &v };
        if (keep == nullptr || (v.isHeld() && ! keep->isHeld()) || (v.isHeld() == keep->isHeld() && v.age() > keep->age()))
            keep = &v;
    }
    std::sort (held, held + n, [] (const Held& a, const Held& b) { return a.age < b.age; });

    monoCount = 0;
    for (int i = std::max (0, n - 32); i < n; ++i)
        monoStack[monoCount++] = { (uint8_t) clampi (held[i].voice->note(), 0, 127), (uint8_t) (held[i].voice->channel() & 15), held[i].voice->noteVelocity() };
    for (auto& v : voices)
        if (v.isActive() && ! v.isReleased() && &v != keep)
            v.release();
    monoVoice = keep != nullptr ? (int) (keep - voices) : -1;
}

// ---------------------------------------------------------------------------------------------
void Engine::beginTick() noexcept
{
    // parameter smoothing
    for (int k = 0; k < numMoving;)
    {
        const int i = movingList[k];
        const float d = targetNorm[i] - baseNorm[i];
        if (! (std::abs (d) >= 1.0e-4f))                            // arrived (and a NaN would otherwise be carried along for good)
        {
            baseNorm[i] = targetNorm[i];
            moving[i] = false;
            movingList[k] = movingList[--numMoving];
        }
        else
        {
            baseNorm[i] += d * smoothCoef;
            ++k;
        }
        baseValue[i] = info[i].toValue (baseNorm[i]);
    }

    // controllers
    modWheel += (modWheelTarget - modWheel) * ctx.ctrlSmooth;
    bendSmoothed += (global.bend - bendSmoothed) * ctx.ctrlSmooth;

    ctx.bpm = (float) bpm;
    for (int m = 0; m < kNumMacros; ++m) ctx.macro[m] = baseValue[pid::Macro1 + m];
    ctx.modWheel = modWheel;
    ctx.globalBend = bendSmoothed;
    ctx.bendSemis = bendSmoothed * (bendSmoothed >= 0.0f ? baseValue[pid::BendUp] : baseValue[pid::BendDown]);
    ctx.mpe = isOn (baseValue[pid::MpeOn]);
    ctx.mpeBendSemis = baseValue[pid::MpeBend];

    // free-running LFOs; tempo-synced ones follow the song position while the transport runs.
    // A free LFO is one for all voices, so routes to its rate and smoothing are taken from the
    // sources all of them share: the newest voice's, as for the effects (as of the last tick).
    // With no voice last tick, or after a reset, they are the sources at rest as they are now (not
    // what a voice of the sound before a reset left behind).
    const float dt = ctx.tickSeconds;
    if (newest == nullptr)
        restSources();
    std::memcpy (freeLfoValues, baseValue, sizeof (freeLfoValues));
    if (voicePlan.numEntries > 0)
        voicePlan.apply (globalSrc, baseNorm, info, freeLfoValues);

    // A synced LFO or sequencer has its rate from the tempo; a route to RATE still speeds it up or
    // slows it down, by the share the route adds, as it does for one that starts with each note.
    // While the song plays, what that adds or takes away is kept as a distance from where the
    // song position puts it, which starts again at nothing when the transport starts or jumps:
    // with no route it stays locked to the song, and with one a passage played from its start
    // comes out the same every time.
    const double songMoved = ppq - lastTickPpq;
    const double tickBeats = (double) kControlBlock * bpm / (60.0 * sr);
    const bool songJumped = ! playing || ! lastTickPlaying || songMoved < -1.0e-9 || songMoved > 4.0 * tickBeats + 1.0e-9;
    const auto rateShare = [this] (const float* p, int id, int rateIndex)
    {
        return (double) p[rateIndex] / std::max ((double) baseValue[id], 1.0e-4);
    };

    for (int l = 0; l < kNumLfos; ++l)
    {
        const float* p = freeLfoValues + lfoParam (l, 0);
        const int type = toInt (p[LfoP::Type]);
        if (isOn (p[LfoP::Sync]))
        {
            const double beats = divisionBeats (toInt (p[LfoP::Div]));
            const double share = rateShare (p, lfoParam (l, LfoP::Rate), LfoP::Rate);
            if (playing)
            {
                if (songJumped) lfoAhead[l] = 0.0;
                else            { lfoAhead[l] += (share - 1.0) * songMoved / beats; lfoAhead[l] -= std::floor (lfoAhead[l]); }
                double ph = ppq / beats + (double) p[LfoP::Phase] + lfoAhead[l];
                ph -= std::floor (ph);
                if ((float) ph < lockedPhase[l] - 0.5f)            // wrapped: next random step
                {
                    freeLfo[l].shA = freeLfo[l].shB;
                    freeLfo[l].shB = freeLfo[l].rng.uni();
                }
                lockedPhase[l] = (float) ph;
                freeLfo[l].phase = ph;
                freeLfo[l].advance (shapes.shape[l], type, LfoMode::Free, 0.0f, dt, 0.0f, 0.0f, p[LfoP::Smooth]);
            }
            else
                freeLfo[l].advance (shapes.shape[l], type, LfoMode::Free, (float) (bpm / (60.0 * beats) * share), dt, 0.0f, 0.0f, p[LfoP::Smooth]);
        }
        else
            freeLfo[l].advance (shapes.shape[l], type, LfoMode::Free, p[LfoP::Rate], dt, 0.0f, 0.0f, p[LfoP::Smooth]);
    }

    // free-running sequencers, the same way: locked to the song position while the transport runs,
    // with routes to their rate, glide and swing taken from the shared sources as for the free LFOs
    ++tickCount;
    for (int q = 0; q < kNumSeqs; ++q)
    {
        const float* p = freeLfoValues + seqParam (q, 0);
        SeqSettings s;
        s.steps = toInt (p[SeqP::Steps]);
        s.mode  = SeqMode::Free;
        s.dir   = toInt (p[SeqP::Dir]);
        s.start = toInt (p[SeqP::Start]) - 1;
        s.glide = p[SeqP::Glide];
        s.swing = p[SeqP::Swing];
        SeqState& f = freeSeq[q];
        if (isOn (p[SeqP::Sync]))
        {
            const double beats = divisionBeats (toInt (p[SeqP::Div]));
            const double share = rateShare (p, seqParam (q, SeqP::Rate), SeqP::Rate);
            if (playing)
            {
                if (songJumped) seqAhead[q] = 0.0;
                else            seqAhead[q] += (share - 1.0) * songMoved / beats;
                f.pos = ppq / beats + seqAhead[q];
            }
            f.evaluate (f.pos, false, shapes.seq[q], s);
            if (! playing) f.pos += bpm / (60.0 * beats) * share * dt;
        }
        else
        {
            f.evaluate (f.pos, false, shapes.seq[q], s);
            f.pos += (double) p[SeqP::Rate] * dt;
        }
    }
    lastTickPpq = ppq;
    lastTickPlaying = playing;

    // voices
    numActive = 0;
    newest = nullptr;
    const int engineTick = kControlBlock * os;
    for (auto& v : voices)
    {
        if (! v.isActive()) continue;
        v.control (ctx, engineTick);
        ++numActive;
        if (! v.isKilling() && (newest == nullptr || v.age() > newest->age()))
            newest = &v;
    }

    // modulation of the effects and master parameters: the newest voice supplies the sources
    if (newest != nullptr)
        globalSrc = newest->sources();
    else
        restSources();

    std::memcpy (globalVal, baseValue, sizeof (globalVal));
    globalPlan.apply (globalSrc, baseNorm, info, globalVal);
}

void Engine::restSources() noexcept
{
    for (int e = 0; e < kNumEnvs; ++e) globalSrc.set (ModSrc::Env1 + e, 0.0f);
    for (int l = 0; l < kNumLfos; ++l) globalSrc.set (ModSrc::Lfo1 + l, freeLfo[l].out);
    for (int m = 0; m < kNumMacros; ++m) globalSrc.set (ModSrc::Macro1 + m, ctx.macro[m]);
    globalSrc.set (ModSrc::Velocity, 0.0f);
    globalSrc.setBipolar (ModSrc::KeyTrack, 0.0f);
    globalSrc.set (ModSrc::ModWheel, modWheel);
    globalSrc.set (ModSrc::Aftertouch, global.pressure);
    globalSrc.setBipolar (ModSrc::PitchBend, bendSmoothed);
    globalSrc.set (ModSrc::Random, 0.0f);
    globalSrc.set (ModSrc::Slide, global.slide);
    for (int q = 0; q < kNumSeqs; ++q) globalSrc.setBipolar (ModSrc::Seq1 + q, freeSeq[q].out);
}

// ---------------------------------------------------------------------------------------------
// Notes
// ---------------------------------------------------------------------------------------------
Voice* Engine::currentMonoVoice() noexcept
{
    if (monoVoice < 0)
        return nullptr;
    Voice& v = voices[monoVoice];
    return (v.isActive() && ! v.isKilling()) ? &v : nullptr;
}

// The newest key in the mono stack that the tuning plays, or -1.
int Engine::monoFallBack() const noexcept
{
    int k = monoCount - 1;
    while (k >= 0 && tuning.silent[monoStack[k].note])
        --k;
    return k;
}

Voice* Engine::allocateVoice() noexcept
{
    for (auto& v : voices)
        if (! v.isActive()) return &v;

    // every physical voice is busy: take the quietest one that is already fading out
    Voice* best = nullptr;
    for (auto& v : voices)
        if (v.isKilling() && (best == nullptr || v.level() < best->level())) best = &v;
    if (best == nullptr)
        for (auto& v : voices)
            if (best == nullptr || v.age() < best->age()) best = &v;
    // It may still be sounding (more notes stolen at once than there are spare voices, each still
    // in its fade): what it has left goes on from the tail, fading out, and is not cut off between
    // two samples, which clicked.
    if (! tailL.empty())
        tailLeft = std::max (tailLeft, best->renderTail (tailL.data(), tailR.data(), tailPos, tailMask,
                                                         (int) std::ceil (kTakeOverFade * ctx.engineRate)));
    best->reset();
    return best;
}

// Notes that start together share the sequencers' seed and Per Note step. Played on keys, a chord's
// notes are rarely on the same sample (a hand, a strum, a humanised part spread them over some
// milliseconds), so a note within 30 ms of the first of a chord still belongs to it. The
// arpeggiator's notes are its own steps, however fast: they share only a control tick.
// While the song plays they must be together in the song too, as for the arpeggiator's grid: a
// note at the start of a loop the host has just gone round is milliseconds after the loop's last
// note in the engine's own time, and it took that note's dice and not the ones its place in the
// song gives (so the first time round played differently from the rest).
void Engine::prepareSeqNote (bool fromArp) noexcept
{
    const uint64_t together = fromArp ? 0u : (uint64_t) std::max (1.0, std::round (0.03 * sr / (double) kControlBlock));
    bool chord = seqSeedTick != ~0ull && tickCount - seqSeedTick <= together && playing == seqSeedPlaying;
    if (chord && playing)
    {
        const double moved = ppq - seqSeedPpq, window = (double) (together + 1) * kControlBlock * bpm / (60.0 * sr);
        chord = std::abs (moved) <= window;
    }
    if (chord)
        return;
    seqSeedTick = tickCount;
    seqSeedPpq = ppq;
    seqSeedPlaying = playing;
    // With the song playing, a note's dice (chance, random order) come from where in the song it
    // starts, so a passage plays the same every time, and a bounce as it was heard. (From a
    // generator, they depended on how many notes had been played before.)
    if (playing)
    {
        uint64_t z = (uint64_t) std::llround (ppq * 960.0) + 0x9E3779B97F4A7C15ull;            // (ppq is where the note is, to a 960th of a beat)
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        ctx.seqSeed = (uint32_t) ((z ^ (z >> 31)) >> 16) | 1u;
    }
    else
        ctx.seqSeed = seqRng.nextU32();
    ctx.seqNoteStep = seqNoteCounter++;
}

void Engine::noteOn (int ch, int note, float velocity, bool fromArp) noexcept
{
    if (note >= 0 && note < 128 && tuning.silent[note])
        return;                                         // a key the tuning's keyboard mapping leaves out
    prepareSeqNote (fromArp);
    const int mode = toInt (baseValue[pid::VoiceMode]);
    const float glide = baseValue[pid::GlideTime];
    const bool glideLegatoOnly = isOn (baseValue[pid::GlideLegato]);
    const bool overlapping = numHeld > 0;
    {
        // a key pressed twice without letting go is still one key (a second note-on with no note-off between)
        bool& down = keyIsDown[ch & 15][clampi (note, 0, 127)];
        if (! down) { down = true; ++numHeld; }
    }
    note = clampi (note, 0, 127);

    if (mode != VoiceMode::Poly)
    {
        // most recent key wins (under MPE a key is its pitch on its channel: the same pitch held
        // on two channels is two keys, as in Poly)
        for (int i = 0; i < monoCount; ++i)
            if (monoStack[i].note == note && (! ctx.mpe || monoStack[i].channel == ch))
            {
                for (int j = i; j < monoCount - 1; ++j) monoStack[j] = monoStack[j + 1];
                --monoCount;
                break;
            }
        if (monoCount >= 32)
        {
            for (int j = 0; j < 31; ++j) monoStack[j] = monoStack[j + 1];
            monoCount = 31;
        }
        monoStack[monoCount++] = { (uint8_t) note, (uint8_t) ch, velocity };

        if (Voice* v = currentMonoVoice())
        {
            const bool legato = overlapping && (v->isHeld() || v->isSustained());
            const bool retrigger = mode == VoiceMode::Mono || ! legato;
            v->changeNote (ctx, note, velocity, ch, retrigger, (glideLegatoOnly && ! legato) ? 0.0f : glide);
            lastPitch = tuning.pitch[note];
            return;
        }
    }
    else
    {
        const bool mpe = ctx.mpe;
        int sounding = 0;
        for (auto& v : voices)
        {
            if (! v.isActive() || v.isKilling()) continue;
            // the same key again: let the earlier note ring out rather than pile up
            if (v.note() == note && (! mpe || v.channel() == ch) && ! v.isReleased())
                v.release();
            ++sounding;
        }

        const int limit = clampi (toInt (baseValue[pid::PolyVoices]), 1, kMaxVoices);
        while (sounding >= limit)
        {
            Voice* victim = nullptr;
            for (auto& v : voices)                         // quietest released voice first
                if (v.isActive() && ! v.isKilling() && v.isReleased() && (victim == nullptr || v.level() < victim->level()))
                    victim = &v;
            if (victim == nullptr)
                for (auto& v : voices)                     // otherwise the oldest note
                    if (v.isActive() && ! v.isKilling() && (victim == nullptr || v.age() < victim->age()))
                        victim = &v;
            if (victim == nullptr) break;
            victim->kill();
            --sounding;
        }
    }

    Voice* v = allocateVoice();
    const float from = (glide > 0.0005f && lastPitch >= 0.0f && ! (glideLegatoOnly && ! overlapping)) ? lastPitch : -1.0f;
    v->start (ctx, note, velocity, ch, from, glide, rng.nextU32(), ++ageCounter);
    // The note's first step covers only what is left of this tick. (A whole tick's step, squeezed
    // into what was left, put its envelopes and LFOs up to a tick ahead, and its onset sharper or
    // softer, by where in the tick the note fell.)
    v->control (ctx, std::max (1, tickLeft) * os, (float) std::max (0, tickLeft) / (float) kControlBlock);
    lastPitch = tuning.pitch[note];
    if (mode != VoiceMode::Poly)
        monoVoice = (int) (v - voices);
}

// `pedalHolds` is false for the arpeggiator's own notes: with the arpeggiator on the pedal latches
// the keys, and the notes it plays keep their length.
void Engine::noteOff (int ch, int note, bool pedalHolds) noexcept
{
    {
        bool& down = keyIsDown[ch & 15][clampi (note, 0, 127)];
        if (down) { down = false; numHeld = std::max (0, numHeld - 1); }       // (a note-off for a key not down changes nothing)
    }
    const int mode = toInt (baseValue[pid::VoiceMode]);
    const bool sustain = sustainDown && pedalHolds;

    if (mode != VoiceMode::Poly)
    {
        const bool mpe = ctx.mpe;
        for (int i = 0; i < monoCount; ++i)
            if (monoStack[i].note == note && (! mpe || monoStack[i].channel == (ch & 15)))
            {
                for (int j = i; j < monoCount - 1; ++j) monoStack[j] = monoStack[j + 1];
                --monoCount;
                break;
            }

        // (under MPE, the voice is let go only by the key that is sounding it: the same pitch let
        // go on another channel stopped the note the other hand still held)
        Voice* v = currentMonoVoice();
        if (v == nullptr || v->note() != note || (mpe && (v->channel() & 15) != (ch & 15)) || v->isReleased())
            return;

        // Fall back to the key still held. Mono restarts the envelopes for it, as for every note it
        // plays; Legato slides back to it. (Mono slid back too: with a plucked envelope, the key
        // returned to was silent.)
        const int fallBack = monoFallBack();
        if (fallBack >= 0)
        {
            const MonoKey& k = monoStack[fallBack];
            v->changeNote (ctx, k.note, k.velocity, k.channel, mode == VoiceMode::Mono, baseValue[pid::GlideTime]);
            lastPitch = tuning.pitch[k.note];
        }
        else if (sustain) v->sustain();
        else              v->release();
        return;
    }

    const bool mpe = ctx.mpe;
    for (auto& v : voices)
        if (v.isActive() && v.isHeld() && v.note() == note && (! mpe || v.channel() == ch))
        {
            if (sustain) v.sustain();
            else         v.release();
        }
}

void Engine::releaseAll (bool immediately) noexcept
{
    for (auto& v : voices)
    {
        if (! v.isActive()) continue;
        if (immediately) v.kill();
        else if (! v.isReleased()) v.release();
    }
    monoCount = 0;
    numHeld = 0;
    std::memset (keyIsDown, 0, sizeof (keyIsDown));
}

void Engine::keyDown (int ch, int note, float velocity) noexcept
{
    velocity = clamp (velocity, 0.0f, 1.0f);
    keyVelocity[ch & 15][clampi (note, 0, 127)] = velocity;
    keyOrder[ch & 15][clampi (note, 0, 127)] = ++keyCounter;
    if (arpOn) arp.keyDown (note, velocity, ch, ctx.mpe);
    else       noteOn (ch, note, velocity);
}

void Engine::keyUp (int ch, int note) noexcept
{
    if (arpOn) arp.keyUp (note, ch, ctx.mpe);
    else       noteOff (ch, note);
}

void Engine::handleEvent (const Event& e) noexcept
{
    const int ch = e.channel & 15;
    const bool perNote = ctx.mpe && ch != 0;           // MPE lower zone: channel 1 is the master channel

    switch (e.type)
    {
        case Event::NoteOn:
            if (e.value > 0.0f) keyDown (ch, e.number, e.value);
            else                keyUp (ch, e.number);
            break;

        case Event::NoteOff:
            keyUp (ch, e.number);
            break;

        case Event::PitchBend:
            (perNote ? channel[ch] : global).bend = clamp (e.value, -1.0f, 1.0f);
            break;

        case Event::ChannelPressure:
            (perNote ? channel[ch] : global).pressure = clamp01 (e.value);
            break;

        case Event::PolyPressure:
            for (auto& v : voices)
                if (v.isActive() && v.note() == e.number && (! ctx.mpe || v.channel() == ch))
                    v.setPolyPressure (clamp01 (e.value));
            break;

        case Event::Controller:
            switch (e.number)
            {
                case 1:  modWheelTarget = clamp01 (e.value); break;
                case 64:
                    if (e.value >= 0.5f) sustainDown = true;
                    else                 pedalUp();
                    latchArp();
                    break;
                case 74:  (perNote ? channel[ch] : global).slide = clamp01 (e.value); break;
                case 121:
                {
                    // Reset All Controllers (MIDI RP-015): the wheel, bend, pressure, slide and the
                    // pedal go back to rest; volume, pan and the notes are left alone. On an MPE
                    // note channel only that channel's bend, pressure and slide.
                    if (perNote)
                        channel[ch] = ChannelState();
                    else
                    {
                        global = ChannelState();
                        modWheelTarget = 0.0f;
                        pedalUp();
                        latchArp();
                    }
                    for (auto& v : voices)
                        if (v.isActive() && (! ctx.mpe || v.channel() == ch)) v.setPolyPressure (0.0f);
                    break;
                }
                case 120: { Sink s { *this }; arp.flush (s); arp.reset(); releaseAll (true); break; }
                case 123: { Sink s { *this }; arp.flush (s); arp.reset(); releaseAll (false); break; }
                default: break;
            }
            break;

        case Event::AllNotesOff: { Sink s { *this }; arp.flush (s); arp.reset(); releaseAll (false); break; }
        case Event::AllSoundOff: { Sink s { *this }; arp.flush (s); arp.reset(); releaseAll (true); break; }
    }
}

// ---------------------------------------------------------------------------------------------
// Audio
// ---------------------------------------------------------------------------------------------
void Engine::renderVoices (int chunk, int blockPos, const Event* events, int numEvents, int& ev) noexcept
{
    if (osPending != 0 && osGain <= 0.0f && tickLeft <= 0)     // faded out: QUALITY changes where the next control tick begins
    {
        switchOversample (osPending);
        osPending = 0;
    }

    const int m = chunk * os;
    std::fill (mixL, mixL + m, 0.0f);
    std::fill (mixR, mixR + m, 0.0f);

    Sink sink { *this };

    // ARP switched on or off while keys are held: the keys go on, handed to the arpeggiator or
    // back to the voices (they were dropped, silent until pressed again). A key the pedal holds
    // goes over as one the pedal holds.
    struct Handed { uint32_t order; float velocity; uint8_t note, channel; bool down; };
    constexpr int kMaxHanded = 64;
    Handed handed[kMaxHanded];
    int numHanded = 0;
    bool handBack = false;
    const auto hand = [&] (int note, int ch, float velocity, bool down, uint32_t order)
    {
        for (int i = 0; i < numHanded; ++i)
            if (handed[i].note == note && handed[i].channel == ch) return;
        if (numHanded < kMaxHanded)
            handed[numHanded++] = { order, velocity, (uint8_t) note, (uint8_t) ch, down };
    };

    const bool wantArp = isOn (baseValue[pid::ArpOn]);
    const bool arpStarts = wantArp && ! arpOn;
    if (wantArp != arpOn)
    {
        if (wantArp)
        {
            for (int c = 0; c < 16; ++c)
                for (int k = 0; k < 128; ++k)
                    if (keyIsDown[c][k]) hand (k, c, keyVelocity[c][k], true, keyOrder[c][k]);
            for (const auto& v : voices)
                if (v.isActive() && v.isSustained())
                {
                    const int c = v.channel() & 15, k = clampi (v.note(), 0, 127);
                    hand (k, c, keyVelocity[c][k], false, keyOrder[c][k]);
                }
            std::sort (handed, handed + numHanded, [] (const Handed& a, const Handed& b) { return a.order < b.order; });
            releaseAll (false);
        }
        else
        {
            arp.forEachKey ([&] (int note, int ch, float velocity, bool down) { hand (note, ch, velocity, down, 0); });
            arp.flush (sink);
            arp.reset();
            handBack = numHanded > 0;
        }
        arpOn = wantArp;
    }
    if (arpOn)
    {
        Arp::Settings s;
        s.mode = toInt (baseValue[pid::ArpMode]);
        s.octaves = toInt (baseValue[pid::ArpOctaves]);
        s.division = toInt (baseValue[pid::ArpRate]);
        s.gate = baseValue[pid::ArpGate];
        s.swing = baseValue[pid::ArpSwing];
        s.hold = isOn (baseValue[pid::ArpHold]) || sustainDown;
        s.octaveKeys = tuning.keysPerRound;
        arp.sync (s, bpm, sr, playing, ppq);
    }
    if (arpStarts)
    {
        // every key down first, then the pedal's let go: a key let go with none down would start a new phrase
        for (int i = 0; i < numHanded; ++i) arp.keyDown (handed[i].note, handed[i].velocity, handed[i].channel, ctx.mpe);
        for (int i = 0; i < numHanded; ++i) if (! handed[i].down) arp.keyUp (handed[i].note, handed[i].channel, ctx.mpe);
    }

    int done = 0;
    while (done < chunk)
    {
        if (tickLeft <= 0)
        {
            beginTick();
            tickLeft = kControlBlock;
        }

        if (handBack)
        {
            for (int i = 0; i < numHanded; ++i)
            {
                const Handed& k = handed[i];
                if (! k.down && ! sustainDown) continue;   // kept only by HOLD, which goes with the arpeggiator
                noteOn (k.channel, k.note, k.velocity);
                if (! k.down) noteOff (k.channel, k.note, true);
            }
            handBack = false;
        }

        const int now = blockPos + done;
        while (ev < numEvents && events[ev].offset <= now)
            handleEvent (events[ev++]);
        if (arpOn)
            arp.fireDue (sink);

        int len = std::min (chunk - done, tickLeft);
        if (ev < numEvents) len = std::min (len, std::max (1, events[ev].offset - now));
        if (arpOn)          len = std::min (len, arp.samplesToNextEvent());
        len = std::max (1, len);                           // whatever the above made of it, this loop moves on

        float* l = mixL + done * os;
        float* r = mixR + done * os;
        const int n = len * os;
        for (auto& v : voices)
            if (v.isActive()) v.render (l, r, n, tickLeft * os);
        if (tailLeft > 0)
        {
            const int k = std::min (n, tailLeft);
            for (int i = 0; i < k; ++i)
            {
                const int at = (tailPos + i) & tailMask;
                l[i] += tailL[(size_t) at]; r[i] += tailR[(size_t) at];
                tailL[(size_t) at] = tailR[(size_t) at] = 0.0f;
            }
            tailPos = (tailPos + k) & tailMask;
            tailLeft -= k;
        }

        if (arpOn) arp.advance (len);
        if (playing) ppq += (double) len * bpm / (60.0 * sr);
        tickLeft -= len;
        done += len;
    }

    // down to the host rate
    if (os == 4)
    {
        downA[0].process (mixL, mixL, chunk * 2);
        downA[1].process (mixR, mixR, chunk * 2);
    }
    if (os >= 2)
    {
        downB[0].process (mixL, chunkL, chunk);
        downB[1].process (mixR, chunkR, chunk);
    }
    else
    {
        std::copy (mixL, mixL + chunk, chunkL);
        std::copy (mixR, mixR + chunk, chunkR);
    }

    // a QUALITY change on its way (see switchOversample): out, and in again after it
    if (osPending != 0 || osGain < 1.0f)
        for (int i = 0; i < chunk; ++i)
        {
            osGain = osPending != 0 ? std::max (0.0f, osGain - osFadeStep) : std::min (1.0f, osGain + osFadeStep);
            chunkL[i] *= osGain;
            chunkR[i] *= osGain;
        }
}

// The keys held down (or by the pedal), newest first, for the effects that play along with them.
void Engine::noteHeldKeys() noexcept
{
    fxHeld = 0;
    uint64_t ages[4] {};
    for (const auto& v : voices)
    {
        if (! v.isActive() || v.isReleased() || v.isKilling() || ! std::isfinite (v.pitch())) continue;
        int at = fxHeld;
        while (at > 0 && ages[at - 1] < v.age()) --at;
        if (at >= 4) continue;
        for (int k = std::min (fxHeld, 3); k > at; --k) { ages[k] = ages[k - 1]; fxHeldPitch[k] = fxHeldPitch[k - 1]; }
        ages[at] = v.age();
        fxHeldPitch[at] = v.pitch();
        fxHeld = std::min (fxHeld + 1, 4);
    }
}

void Engine::process (float* outL, float* outR, int numSamples, const Event* events, int numEvents,
                      const Transport& transport) noexcept
{
    ScopedNoDenormals noDenormals;

    pullSharedState();
    updateParams();

    if (resetFlag.exchange (false, std::memory_order_acq_rel))
    {
        // The player's hands have not moved: the wheel, the bend and a pedal held down stay where
        // they are. (The pedal and the bend went back to rest, so the notes after a host's reset
        // were not sustained, nor bent, until the pedal or the wheel was moved again.)
        const float wheel = modWheelTarget, bend = global.bend;
        const bool pedal = sustainDown;
        reset();
        modWheel = modWheelTarget = wheel;
        global.bend = bendSmoothed = bend;
        sustainDown = pedal;
    }

    if (panic.exchange (false, std::memory_order_acq_rel))
    {
        Sink s { *this };
        arp.flush (s);
        arp.reset();
        releaseAll (true);
        sustainDown = false;
    }

    // A host can hand over a tempo or a position that is not a number, or one far beyond any
    // song. Neither is used then: the tempo stays where it was and the transport counts as stopped.
    const bool clockOk = std::isfinite (transport.bpm) && std::isfinite (transport.ppq) && std::abs (transport.ppq) < 1.0e12;
    if (clockOk) bpm = clamp ((float) transport.bpm, 1.0f, 999.0f);         // (a very slow song is still that slow)
    playing = transport.playing && clockOk;
    if (playing) ppq = transport.ppq;

    // The effects and the master gain work tick by tick, on the control ticks the voices use, which
    // run on from one host block to the next. Their values change only where a tick begins, and
    // what ramps arrives where the tick ends: a host block that ends inside a tick goes only part
    // of the way. So a route to an effect or to the master is heard the same at any block size
    // (chunks counted from the start of each block made the host's block size decide when each
    // value was read and how long each ramp was).
    int pos = 0, ev = 0;
    while (pos < numSamples)
    {
        const int toTickEnd = tickLeft > 0 ? tickLeft : kControlBlock;
        const int chunk = std::min ({ kFxChunk, toTickEnd, numSamples - pos });
        if (toTickEnd == kControlBlock) noteHeldKeys();      // (as the tick begins: block sizes change nothing)
        renderVoices (chunk, pos, events, numEvents, ev);

        // FM and folded waves can sit off-centre; take the offset out before it eats head-room
        for (int i = 0; i < chunk; ++i)
        {
            const float yl = chunkL[i] - dcIn[0] + dcCoef * dcOut[0];
            const float yr = chunkR[i] - dcIn[1] + dcCoef * dcOut[1];
            dcIn[0] = chunkL[i]; dcIn[1] = chunkR[i];
            chunkL[i] = dcOut[0] = yl; chunkR[i] = dcOut[1] = yr;
        }

        FxContext fxContext;
        fxContext.numHeld = fxHeld;
        std::copy (fxHeldPitch, fxHeldPitch + 4, fxContext.heldPitch);
        fxContext.bpm = bpm;
        fxContext.playing = playing;
        fxContext.ppq = playing ? ppq - (double) chunk * bpm / (60.0 * sr) : 0.0;     // (the voices moved ppq to the chunk's end)
        fx.process (chunkL, chunkR, chunk, globalVal, fxRack, fxContext, toTickEnd);

        // master
        const float volume = globalVal[pid::MasterVolume];
        const float gainTarget = volume <= -59.9f ? 0.0f : dbToGain (volume);
        if (masterFresh) { masterGain = gainTarget; masterFresh = false; }
        const float gainStep = (gainTarget - masterGain) / (float) std::max (toTickEnd, chunk);
        float g = masterGain;
        for (int i = 0; i < chunk; ++i)
        {
            g += gainStep;
            chunkL[i] *= g; chunkR[i] *= g;
        }
        masterGain = chunk < toTickEnd ? g : gainTarget;

        if (isOn (baseValue[pid::LimiterOn]))
            limiter.process (chunkL, chunkR, chunk);

        // Never let a broken number out of the plug-in. A sample that is not a number, or one so
        // large that something has run away, silences this chunk and starts everything that could
        // be carrying the fault afresh. A sample that is merely far too loud is a real one (the
        // limiter is off and the gains are extreme): it is held to the ceiling and played.
        constexpr float ceiling = 64.0f, runaway = 1.0e6f;
        bool bad = false;
        float pkL = 0.0f, pkR = 0.0f;
        for (int i = 0; i < chunk; ++i)
        {
            const float al = std::abs (chunkL[i]), ar = std::abs (chunkR[i]);
            if (! (al < runaway) || ! (ar < runaway)) { bad = true; break; }
            if (al > ceiling) chunkL[i] = chunkL[i] < 0.0f ? -ceiling : ceiling;
            if (ar > ceiling) chunkR[i] = chunkR[i] < 0.0f ? -ceiling : ceiling;
            pkL = std::max (pkL, std::min (al, ceiling)); pkR = std::max (pkR, std::min (ar, ceiling));
        }
        if (bad)
        {
            std::fill (chunkL, chunkL + chunk, 0.0f);
            std::fill (chunkR, chunkR + chunk, 0.0f);
            for (auto& v : voices) v.reset();
            clearTail();
            fx.reset();
            limiter.prepare ((float) sr);
            for (int c = 0; c < 2; ++c) { downA[c].reset(); downB[c].reset(); }
            dcIn[0] = dcIn[1] = dcOut[0] = dcOut[1] = 0.0f;
            pkL = pkR = 0.0f;

            // whatever was gliding or smoothed may be carrying the fault too: every parameter is
            // read again from its target, so the sound comes back as soon as the cause has gone
            paramsFresh = masterFresh = true;
            tickLeft = 0;
            if (! std::isfinite (modWheel) || ! std::isfinite (modWheelTarget)) modWheel = modWheelTarget = 0.0f;
            if (! std::isfinite (bendSmoothed)) bendSmoothed = 0.0f;
            disp.guardTrips.fetch_add (1, std::memory_order_relaxed);
        }

        std::copy (chunkL, chunkL + chunk, outL + pos);
        std::copy (chunkR, chunkR + chunk, outR + pos);

        if (pkL > disp.peakL.load (std::memory_order_relaxed)) disp.peakL.store (pkL, std::memory_order_relaxed);
        if (pkR > disp.peakR.load (std::memory_order_relaxed)) disp.peakR.store (pkR, std::memory_order_relaxed);
        int sp = disp.scopePos.load (std::memory_order_relaxed);
        for (int i = 0; i < chunk; ++i)
        {
            disp.scope[sp].store (0.5f * (chunkL[i] + chunkR[i]), std::memory_order_relaxed);
            sp = (sp + 1) & (kScopeSize - 1);
        }
        disp.scopePos.store (sp, std::memory_order_relaxed);

        pos += chunk;
    }

    for (; ev < numEvents; ++ev)
        handleEvent (events[ev]);

    // Events the block did not reach: a block of no samples at all (a host's flush) can still
    // carry a note-off, which must not be lost or the note would sound on for good.
    while (ev < numEvents)
        handleEvent (events[ev++]);

    updateDisplay (numSamples);
}

void Engine::updateDisplay (int numSamples) noexcept
{
    disp.activeVoices.store (numActive, std::memory_order_relaxed);
    disp.limiterGain.store (isOn (baseValue[pid::LimiterOn]) ? limiter.currentGain() : 1.0f, std::memory_order_relaxed);
    disp.compressorDb.store (fx.compressorReductionDb(), std::memory_order_relaxed);
    disp.bpm.store ((float) bpm, std::memory_order_relaxed);

    tail.store ((float) (FxChain::tailSeconds (globalVal, fxRack, bpm) + (double) baseValue[envParam (0, EnvP::Release)]),
                std::memory_order_relaxed);

    displayCountdown -= numSamples;
    if (displayCountdown > 0)
        return;
    displayCountdown = (int) (sr / 60.0);

    float norm[kNumParams];
    numShown = 0;
    if (newest != nullptr)
    {
        voicePlan.applyNorm (newest->sources(), baseNorm, norm);
        for (int d = 0; d < voicePlan.numDests; ++d)
        {
            const int id = voicePlan.dests[d];
            disp.modNorm[id].store (norm[id], std::memory_order_relaxed);
            shownDests[numShown++] = id;
        }
        for (int o = 0; o < kNumOscs; ++o) disp.oscPos[o].store (newest->oscDisplayPos (o), std::memory_order_relaxed);
        for (int e = 0; e < kNumEnvs; ++e)
        {
            const Envelope& env = newest->envelope (e);
            disp.envLevel[e].store (env.level(), std::memory_order_relaxed);
            disp.envStage[e].store ((int) env.currentStage(), std::memory_order_relaxed);
            disp.envPos[e].store (env.stagePosition(), std::memory_order_relaxed);
        }
        disp.pitch.store (newest->pitch(), std::memory_order_relaxed);
    }
    else
    {
        for (int d = 0; d < voicePlan.numDests; ++d)
            disp.modNorm[voicePlan.dests[d]].store (-1.0f, std::memory_order_relaxed);
        for (int e = 0; e < kNumEnvs; ++e)
        {
            disp.envLevel[e].store (0.0f, std::memory_order_relaxed);
            disp.envStage[e].store (0, std::memory_order_relaxed);
        }
        disp.pitch.store (-1.0f, std::memory_order_relaxed);
    }

    globalPlan.applyNorm (globalSrc, baseNorm, norm);
    for (int d = 0; d < globalPlan.numDests; ++d)
    {
        const int id = globalPlan.dests[d];
        disp.modNorm[id].store (norm[id], std::memory_order_relaxed);
        shownDests[numShown++] = id;
    }

    for (int l = 0; l < kNumLfos; ++l)
    {
        // no playhead while nothing sounds: an idle editor then has nothing to redraw
        const bool free = toInt (baseValue[lfoParam (l, LfoP::Mode)]) == LfoMode::Free;
        disp.lfoPhase[l].store (newest == nullptr ? -1.0f : (free ? (float) freeLfo[l].phase : newest->lfoPhase (l)), std::memory_order_relaxed);
        disp.lfoValue[l].store (globalSrc.uni[ModSrc::Lfo1 + l], std::memory_order_relaxed);
    }
    for (int q = 0; q < kNumSeqs; ++q)
    {
        const bool free = toInt (baseValue[seqParam (q, SeqP::Mode)]) == SeqMode::Free;
        disp.seqStep[q].store (newest == nullptr ? -1 : (free ? freeSeq[q].index : newest->seqIndex (q)), std::memory_order_relaxed);
        disp.seqValue[q].store (globalSrc.bi[ModSrc::Seq1 + q], std::memory_order_relaxed);
    }
}

} // namespace cno
