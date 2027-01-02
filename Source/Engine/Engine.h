// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - the complete instrument: MIDI in, stereo audio out.
// No framework dependency; the plug-in wrapper and the offline tools both drive this class.
#pragma once

#include "Arp.h"
#include "Effects.h"
#include "Voice.h"

namespace cno
{

struct Event
{
    enum Type : uint8_t { NoteOn, NoteOff, PitchBend, ChannelPressure, PolyPressure, Controller, AllNotesOff, AllSoundOff };

    int     offset = 0;         // samples from the start of the block
    Type    type = NoteOn;
    uint8_t channel = 0;        // 0..15
    uint8_t number = 0;         // note or controller number
    float   value = 0.0f;       // velocity / pressure / controller 0..1, pitch bend -1..1
};

struct Transport
{
    double bpm = 120.0;
    double ppq = 0.0;           // position in quarter notes at the start of the block
    bool   playing = false;
};

// Pitch of every key in MIDI note numbers (fractions allowed), for micro-tuning. A silent key
// (one a keyboard mapping leaves out) plays nothing.
struct Tuning
{
    static constexpr float lowest = -64.0f, highest = 192.0f;       // the pitches the voices can play (0.2 Hz to 536 kHz)
    float pitch[128];
    bool silent[128] {};
    // Keys from one note of the scale to the same note a round higher (one period of the scale or
    // of the keyboard mapping: an octave, mostly). The arpeggiator's OCTAVES move by this many keys.
    int keysPerRound = 12;
    Tuning() noexcept { for (int i = 0; i < 128; ++i) pitch[i] = (float) i; }
};

// The drawn parts of the modulators: the LFO shapes and the step sequencers' patterns.
struct LfoShapes
{
    LfoShape shape[kNumLfos];
    SeqPattern seq[kNumSeqs];
    LfoShapes() noexcept { for (auto& s : shape) s = LfoShape::triangle(); }
};

constexpr int kNumPhysicalVoices = kMaxVoices + 8;      // spare voices let stolen notes fade out instead of click
constexpr int kFxChunk = 64;                            // most host samples the effects are given at once (they work tick by tick, kControlBlock)
constexpr int kScopeSize = 2048;

// What the user interface reads back. Written on the audio thread.
struct EngineDisplay
{
    std::atomic<int>   activeVoices { 0 };
    std::atomic<int>   guardTrips { 0 };                         // times the output's safety net has had to step in
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };          // highest output sample since the UI last took it
    std::atomic<float> limiterGain { 1.0f }, compressorDb { 0.0f };
    std::atomic<float> modNorm[kNumParams];                      // modulated position 0..1, or -1 if not modulated
    std::atomic<float> oscPos[kNumOscs];                         // playback position (sample / granular) or phase
    std::atomic<float> lfoPhase[kNumLfos], lfoValue[kNumLfos];
    std::atomic<int>   seqStep[kNumSeqs];                        // pattern index playing, -1 when silent
    std::atomic<float> seqValue[kNumSeqs];                       // -1..1
    std::atomic<float> envLevel[kNumEnvs];
    std::atomic<int>   envStage[kNumEnvs];                       // Envelope::Stage of the newest voice
    std::atomic<float> envPos[kNumEnvs];                         // 0..1 through that stage
    std::atomic<float> pitch { -1.0f };                          // of the newest voice, MIDI note; -1 when silent
    std::atomic<float> bpm { 120.0f };                           // tempo the engine is running at
    std::atomic<float> scope[kScopeSize];                        // recent output, mono
    std::atomic<int>   scopePos { 0 };

    EngineDisplay() noexcept
    {
        for (auto& m : modNorm) m.store (-1.0f);
        for (auto& o : oscPos) o.store (0.0f);
        for (auto& p : lfoPhase) p.store (0.0f);
        for (auto& v : lfoValue) v.store (0.5f);
        for (auto& q : seqStep) q.store (-1);
        for (auto& q : seqValue) q.store (0.0f);
        for (auto& e : envLevel) e.store (0.0f);
        for (auto& e : envStage) e.store (0);
        for (auto& e : envPos) e.store (0.0f);
        for (auto& s : scope) s.store (0.0f);
    }
};

// Hands an immutable object from a non-realtime thread to the audio thread. The audio thread
// never waits, allocates or frees: retired objects are destroyed by whichever non-realtime call
// comes next.
template <typename T>
class SharedSlot
{
public:
    ~SharedSlot() = default;

    void set (std::shared_ptr<const T> value)                // any non-realtime thread
    {
        std::shared_ptr<const T> garbageA, garbageB;
        lock();
        garbageA = std::move (retired);
        garbageB = std::move (pending);
        pending = std::move (value);
        hasPending.store (true, std::memory_order_release);
        unlock();
    }

    void collectGarbage()                                    // any non-realtime thread
    {
        std::shared_ptr<const T> garbage;
        lock();
        garbage = std::move (retired);
        unlock();
    }

    const T* get() noexcept                                  // audio thread
    {
        if (hasPending.load (std::memory_order_acquire) && ! busy.test_and_set (std::memory_order_acquire))
        {
            if (retired == nullptr)
            {
                retired = std::move (current);
                current = std::move (pending);
                hasPending.store (false, std::memory_order_release);
            }
            busy.clear (std::memory_order_release);
        }
        return current.get();
    }

private:
    void lock() noexcept   { while (busy.test_and_set (std::memory_order_acquire)) {} }
    void unlock() noexcept { busy.clear (std::memory_order_release); }

    std::shared_ptr<const T> current, pending, retired;
    std::atomic<bool> hasPending { false };
    std::atomic_flag busy = ATOMIC_FLAG_INIT;
};

// =============================================================================================
class Engine
{
public:
    Engine();

    void prepare (double sampleRate);
    void reset() noexcept;                          // silence everything (not while process() is running)

    // ---- audio thread ----
    ParamValues& params() noexcept { return target; }          // fill in before each process()
    void process (float* outL, float* outR, int numSamples, const Event* events, int numEvents,
                  const Transport& transport) noexcept;

    // ---- any thread ----
    void setModMatrix (const ModMatrix& m) noexcept  { matrixBox.post (m); }
    void setLfoShapes (const LfoShapes& s) noexcept  { shapeBox.post (s); }
    void setFxRack (const FxRack& r) noexcept        { if (r.isValid()) rackBox.post (r); }
    // (A pitch that is not a number plays its own key, and one far off the keyboard is held to
    // its edges: the voices turn a pitch into a whole number of frames, which a NaN cannot be.)
    void setTuning (const Tuning& t) noexcept
    {
        Tuning safe = t;
        for (int i = 0; i < 128; ++i)
            safe.pitch[i] = std::isfinite (safe.pitch[i]) ? std::clamp (safe.pitch[i], Tuning::lowest, Tuning::highest) : (float) i;
        safe.keysPerRound = std::clamp (safe.keysPerRound, 1, 127);
        tuningBox.post (safe);
    }
    void setResources (std::shared_ptr<const Resources> r) { resources.set (std::move (r)); }
    void collectGarbage()                            { resources.collectGarbage(); }
    void requestPanic() noexcept                     { panic.store (true, std::memory_order_release); }     // stop all notes
    void requestReset() noexcept                     { resetFlag.store (true, std::memory_order_release); } // ... and clear every tail

    const EngineDisplay& display() const noexcept    { return disp; }
    EngineDisplay& display() noexcept                { return disp; }
    double sampleRate() const noexcept               { return sr; }
    double tailSeconds() const noexcept              { return (double) tail.load (std::memory_order_relaxed); }

private:
    struct Sink                                      // where the arpeggiator's notes go
    {
        Engine& e;
        void noteOn (int ch, int note, float velocity) noexcept { e.noteOn (ch, note, velocity, true); }
        void noteOff (int ch, int note) noexcept                { e.noteOff (ch, note, false); }
    };

    void pullSharedState() noexcept;
    void updateParams() noexcept;
    void setOversample (int factor) noexcept;
    void switchOversample (int factor) noexcept;
    void switchVoiceMode (int from, int to) noexcept;
    void pedalUp() noexcept;
    void latchArp() noexcept;                   // the arpeggiator's HOLD, from the pedal's own sample
    void beginTick() noexcept;
    void restSources() noexcept;                    // globalSrc as it is with no voice sounding
    void renderVoices (int chunk, int blockPos, const Event* events, int numEvents, int& eventIndex) noexcept;
    void noteHeldKeys() noexcept;
    void handleEvent (const Event& e) noexcept;
    void keyDown (int channel, int note, float velocity) noexcept;
    void keyUp (int channel, int note) noexcept;
    void noteOn (int channel, int note, float velocity, bool fromArp = false) noexcept;
    void noteOff (int channel, int note, bool pedalHolds = true) noexcept;
    void releaseAll (bool immediately) noexcept;
    Voice* currentMonoVoice() noexcept;
    int    monoFallBack() const noexcept;
    Voice* allocateVoice() noexcept;
    void updateDisplay (int numSamples) noexcept;

    double sr = 48000.0;
    int    os = 0;                                   // oversampling factor in use (0 = not set up yet)
    int    maxOs = 4;
    // QUALITY changed while notes sound: the voices fade out, are set up again for the new rate,
    // and the notes that were held start again (see switchOversample).
    int    osPending = 0;                            // the factor that waits for the fade (0: none)
    float  osGain = 1.0f, osFadeStep = 1.0f / 240.0f;
    const ParamInfo* info = nullptr;

    // parameters
    ParamValues target;
    float lastTarget[kNumParams], targetNorm[kNumParams], baseNorm[kNumParams], baseValue[kNumParams], globalVal[kNumParams];
    float freeLfoValues[kNumParams];                // the free LFOs' and sequencers' parameters with their routes applied
    bool  moving[kNumParams];
    int   movingList[kNumParams];
    int   numMoving = 0;
    bool  paramsFresh = true;
    float smoothCoef = 0.05f;

    // state shared with other threads
    Mailbox<ModMatrix> matrixBox;
    Mailbox<LfoShapes> shapeBox;
    Mailbox<FxRack>    rackBox;
    Mailbox<Tuning>    tuningBox;
    SharedSlot<Resources> resources;
    std::atomic<bool>  panic { false }, resetFlag { false };
    std::atomic<float> tail { 0.0f };

    ModPlan   voicePlan, globalPlan;
    LfoShapes shapes;
    FxRack    fxRack;
    int       fxHeld = 0;                    // the keys the effects follow (FxContext), taken where each tick begins
    float     fxHeldPitch[4] {};
    Tuning    tuning;

    // voices
    Voice voices[kNumPhysicalVoices];
    std::vector<float> combMemory;
    int   combSize = 0;
    // What voices taken over by a new note while they still sounded had left to play, fading out
    // (see allocateVoice), at the engine's rate: a ring whose entry tailPos is the sample now due.
    static constexpr float kTakeOverFade = 0.004f;          // seconds, as long as a stolen note's own fade
    std::vector<float> tailL, tailR;
    int   tailMask = 0, tailPos = 0, tailLeft = 0;
    void  clearTail() noexcept;
    VoiceContext ctx;
    ChannelState global, channel[16];
    LfoState freeLfo[kNumLfos];
    float lockedPhase[kNumLfos] {};
    SeqState freeSeq[kNumSeqs];
    // How far a route to RATE has moved a synced free LFO (in cycles) or sequencer (in steps) on
    // from where the song position puts it, since the transport started or jumped.
    double lfoAhead[kNumLfos] {}, seqAhead[kNumSeqs] {};
    double lastTickPpq = 0.0;
    bool   lastTickPlaying = false;
    Rng      seqRng { kSeqSeed };
    int64_t  seqNoteCounter = 0;
    uint64_t tickCount = 0, seqSeedTick = ~0ull;
    double   seqSeedPpq = 0.0;                      // where in the song the notes sharing the seed began
    bool     seqSeedPlaying = false;                // ... and whether it was playing
    ModSources globalSrc;
    float modWheel = 0.0f, modWheelTarget = 0.0f, bendSmoothed = 0.0f;
    bool  sustainDown = false;
    uint64_t ageCounter = 0;
    static constexpr uint32_t kEngineSeed = 0x2545f491u, kFreeLfoSeed = 0x1234u, kSeqSeed = 0x6a09e667u;
    void prepareSeqNote (bool fromArp) noexcept;
    Rng   rng { kEngineSeed };
    float lastPitch = -1.0f;
    int   numHeld = 0;                              // keys held down: counted from `keyIsDown`, not from messages
    bool  keyIsDown[16][128] {};
    // Each key as it was last pressed, so the keys held when ARP is switched can be handed over.
    float    keyVelocity[16][128] {};
    uint32_t keyOrder[16][128] {};
    uint32_t keyCounter = 0;
    int   numActive = 0;
    Voice* newest = nullptr;

    struct MonoKey { uint8_t note, channel; float velocity; };
    MonoKey monoStack[32];
    int   monoCount = 0;
    int   monoVoice = -1;
    int   lastVoiceMode = 0;

    Arp   arp;
    bool  arpOn = false;

    // timing
    int    tickLeft = 0;
    double ppq = 0.0, bpm = 120.0;
    bool   playing = false;

    // audio
    float mixL[kFxChunk * kMaxOversample], mixR[kFxChunk * kMaxOversample];
    float chunkL[kFxChunk], chunkR[kFxChunk];
    HalfbandDown downA[2], downB[2];
    FxChain   fx;
    LimiterFx limiter;
    float masterGain = 1.0f;
    bool  masterFresh = true;
    float dcIn[2] {}, dcOut[2] {}, dcCoef = 0.9993f;       // 5 Hz high-pass on the voice mix

    // display
    EngineDisplay disp;
    int displayCountdown = 0;
    int shownDests[2 * kMaxModConnections];
    int numShown = 0;
};

} // namespace cno
