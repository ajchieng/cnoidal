// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - one synthesiser voice: three oscillators, sub and noise into two filters,
// shaped by four envelopes and four LFOs through the modulation matrix.
#pragma once

#include "Filter.h"
#include "Modulation.h"
#include "Oscillator.h"

namespace cno
{

constexpr float kVoiceGain = 0.3f;          // head-room: one full-level voice peaks around -10 dBFS

// Wavetables and samples in use. Immutable; the engine swaps whole sets.
struct Resources
{
    WavetablePtr table[kNumOscs];
    SamplePtr    sample[kNumOscs];
};

// Performance controllers that reach a voice: either the whole keyboard or one MPE channel.
struct ChannelState
{
    float bend = 0.0f;         // -1..1
    float pressure = 0.0f;     // 0..1
    float slide = 0.0f;        // 0..1 (controller 74)
};

// Everything the engine shares with its voices during one control tick.
struct VoiceContext
{
    float engineRate = 96000.0f;
    float tickSeconds = 16.0f / 48000.0f;
    float ctrlSmooth = 0.07f;               // per-tick smoothing of pressure, slide and per-note bend

    const ParamInfo* info = nullptr;
    const float* baseValue = nullptr;       // kNumParams real values, before modulation
    const float* baseNorm = nullptr;        // the same, normalised
    const ModPlan* plan = nullptr;          // per-voice modulation routes
    const LfoShape* lfoShape = nullptr;     // [kNumLfos]
    const LfoState* freeLfo = nullptr;      // [kNumLfos] free-running LFOs shared by all voices
    const SeqPattern* seqPattern = nullptr; // [kNumSeqs]
    const SeqState* freeSeq = nullptr;      // [kNumSeqs] free-running sequencers shared by all voices
    uint32_t seqFixedSeed[kNumSeqs] {};     // for Per Note mode, the same for every note
    uint32_t seqSeed = 1u;                  // for the note about to start (shared by notes that start together)
    int64_t  seqNoteStep = 0;               // step the note about to start holds in Per Note mode
    const Resources* res = nullptr;
    const float* tuning = nullptr;          // [128] pitch of every key, in MIDI note numbers
    const bool*  silent = nullptr;          // [128] keys the tuning leaves out (their pitch is only a placeholder)

    float bpm = 120.0f;
    float macro[kNumMacros] {};
    float modWheel = 0.0f;
    float globalBend = 0.0f;                // -1..1, smoothed
    float bendSemis = 0.0f;                 // the same after the bend range, in semitones
    float mpeBendSemis = 48.0f;
    bool  mpe = false;
    const ChannelState* global = nullptr;
    const ChannelState* channel = nullptr;  // [16]
};

class Voice
{
public:
    // combMemory: 4 * combSize floats that outlive the voice (two filters, two channels).
    void prepare (float engineRate, float* combMemory, int combSize, int oversample = 1) noexcept;
    void reset() noexcept;                                   // silent immediately

    // glideFromPitch < 0 starts on pitch.
    void start (const VoiceContext& ctx, int note, float velocity, int channel, float glideFromPitch,
                float glideSeconds, uint32_t seed, uint64_t age) noexcept;
    void changeNote (const VoiceContext& ctx, int note, float velocity, int channel, bool retrigger, float glideSeconds) noexcept;
    void release() noexcept;
    void sustain() noexcept             { held = false; pedal = true; }
    void kill() noexcept                { killing = true; }
    void setPolyPressure (float p) noexcept { polyPressure = p; }
    // New wavetables or samples have arrived: the voice lets go of the old ones at once, whether it
    // sounds or not, and plays from the new ones (see Engine::pullSharedState).
    void takeResources (const Resources* res) noexcept;

    // control() once per control tick (or right after start), then render() for the samples of that tick.
    // tickShare: how much of a whole tick the envelopes, LFOs, sequencers and glide move on by.
    // Right after start it is the share of the tick that is left, so that a note keeps the same
    // time whatever sample of a tick it starts on.
    void control (const VoiceContext& ctx, int samplesUntilNextTick, float tickShare = 1.0f) noexcept;
    // Adds the next numSamples to the mix. tickRemaining is how many engine samples are left in
    // the current control tick, this call included.
    void render (float* mixL, float* mixR, int numSamples, int tickRemaining) noexcept;
    // For a voice a new note must take over while it still sounds: what it has left to play, its
    // level going to nothing over fadeSamples, added to tailL / tailR (rings of mask + 1 samples)
    // from `at` on. Returns how many samples that is. The voice is to be reset afterwards.
    int renderTail (float* tailL, float* tailR, int at, int mask, int fadeSamples) noexcept;

    bool isActive() const noexcept      { return active; }
    bool isHeld() const noexcept        { return held; }
    bool isSustained() const noexcept   { return pedal; }
    bool isReleased() const noexcept    { return ! held && ! pedal; }
    bool isKilling() const noexcept     { return killing; }
    int  note() const noexcept          { return noteNumber; }
    int  channel() const noexcept       { return midiChannel; }
    float noteVelocity() const noexcept { return velocity; }
    uint64_t age() const noexcept       { return startAge; }
    float level() const noexcept        { return env[0].level(); }
    float pitch() const noexcept        { return pitchNow; }

    const ModSources& sources() const noexcept { return src; }
    const Envelope& envelope (int e) const noexcept { return env[e]; }
    float lfoPhase (int l) const noexcept { return (float) lfo[l].phase; }
    int   seqIndex (int s) const noexcept { return seq[s].index; }
    float oscDisplayPos (int o) const noexcept;

private:
    enum { RawSub = kNumOscs, RawNoise, kNumRaw };

    bool active = false, held = false, pedal = false, killing = false, endAfterRender = false;

    // audio rendered ahead to the end of the control tick (see render())
    void renderAhead (float* outL, float* outR, int numSamples) noexcept;
    float aheadL[kMaxEngineBlock], aheadR[kMaxEngineBlock];
    int   aheadPos = 0, aheadLeft = 0;
    bool  finished = false;
    bool ctrlFresh = true, mixFresh = true;
    int  noteNumber = 60, midiChannel = 0;
    uint64_t startAge = 0;
    float velocity = 1.0f, random = 0.0f, polyPressure = 0.0f;
    float noteBend = 0.0f, pressure = 0.0f, slide = 0.0f;
    float glidePitch = 60.0f, targetPitch = 60.0f, glideRate = 0.0f, pitchNow = 60.0f;
    float killGain = 1.0f;
    float engineRate = 96000.0f;
    Rng rng;

    Envelope env[kNumEnvs];
    LfoState lfo[kNumLfos];
    SeqState seq[kNumSeqs];
    int64_t  noteStep = 0;
    void triggerSeqs (const VoiceContext& ctx, bool all) noexcept;
    ModSources src;
    float val[kNumParams];

    // sources
    WavetableOsc wt[kNumOscs];
    SampleOsc    smp[kNumOscs];
    GranularOsc  grn[kNumOscs];
    SubOsc       sub;
    NoiseOsc     noise;

    bool oscOn[kNumOscs] {};
    int  oscType[kNumOscs] {}, oscXmodMode[kNumOscs] {}, oscXmodSrc[kNumOscs] {}, order[kNumOscs] { 0, 1, 2 };
    float oscXmod[kNumOscs] {};
    float xmodDepthPrev[kNumOscs] {};       // AM / RM depth on a sample or granular oscillator at the end of the last block
    WavetableOsc::Settings wtSet[kNumOscs];
    SampleOsc::Settings    smpSet[kNumOscs];
    GranularOsc::Settings  grnSet[kNumOscs];
    bool subOn = false, subDirect = false, noiseOn = false, noiseDirect = false;
    bool oscDirect[kNumOscs] {};
    int  subShape = 0, noiseType = 0;
    float subFreq = 100.0f, subLevel = 0.0f, subPan = 0.0f;
    float noiseLevel = 0.0f, noisePan = 0.0f, noiseColor = 0.0f, noiseWidth = 1.0f;
    float bal[kNumRaw] {}, balPrev[kNumRaw] {};
    float directPrev[kNumRaw] {};           // 1: the source went straight to the output last block
    float srcFade[kNumRaw] {};              // how far each source is faded in at the end of the last block: 1 while on, 0 while off (ON switched: see renderAhead)
    float oscFadeHz[kNumOscs] {};           // the pitch each oscillator had when last on, for one fading out
    float raw[kNumRaw][kMaxEngineBlock];

    // filters
    MultiFilter flt[kNumFilters];
    MultiFilter::Settings fltSet[kNumFilters];
    bool  fltOn[kNumFilters] {}, fltWasOn[kNumFilters] {};
    float fltFade[kNumFilters] {};          // the share of the filtered sound against the sound going in, as srcFade
    float fltMix[kNumFilters] {}, fltMixPrev[kNumFilters] {};
    float fltGL[kNumFilters] {}, fltGR[kNumFilters] {}, fltGLPrev[kNumFilters] {}, fltGRPrev[kNumFilters] {};
    float routing = 1.0f, routingPrev = 1.0f;

    // output
    float ampL = 0.0f, ampR = 0.0f, ampTargetL = 0.0f, ampTargetR = 0.0f;
    int   rampLeft = 1;
};

} // namespace cno
