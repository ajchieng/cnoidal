// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "PluginProcessor.h"

#include "SafeJson.h"
#include "Controllers.h"
#include "Library.h"
#include "Settings.h"
#include "Engine/Scala.h"

#if CNOIDAL_ASSIST
 #include "Assist/Session.h"
#endif

#include <algorithm>
#include <array>
#include <condition_variable>
#include <mutex>
#include <optional>

namespace cnoidal
{

namespace
{
    const char kStateMagic[4] = { 'C', 'N', 'O', 'I' };
    const char kOldStateMagic[4] = { 'S', 'L', 'T', 'N' };      // a project saved before the synth was renamed
    constexpr int kStateVersion = 1;

    // One host parameter from one row of the engine's parameter table.
    std::unique_ptr<juce::RangedAudioParameter> makeParameter (const cno::ParamInfo& info)
    {
        const cno::ParamInfo* pi = &info;                    // the table lives as long as the process
        const juce::ParameterID id { toJuce (info.id), info.since };     // (the place in an Audio Unit host's list: see ParamInfo::since)
        const juce::String name = toJuce (info.name);
        const bool automatable = (info.flags & cno::kAuto) != 0;

        auto text  = [pi] (float v)                { return toJuce (pi->format (v)); };
        auto value = [pi] (const juce::String& s)  { float v = pi->def; pi->parse (s.toStdString(), v); return v; };

        switch (info.type)
        {
            case cno::PType::Float:
            {
                juce::NormalisableRange<float> range (info.min, info.max,
                    [pi] (float, float, float n) { return pi->toValue (n); },
                    [pi] (float, float, float v) { return pi->toNorm (v); },
                    [pi] (float, float, float v) { return std::isfinite (v) ? juce::jlimit (pi->min, pi->max, v) : pi->def; });

                return std::make_unique<juce::AudioParameterFloat> (id, name, range, info.def,
                    juce::AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([text] (float v, int) { return text (v); })
                        .withValueFromStringFunction (value)
                        .withAutomatable (automatable));
            }

            case cno::PType::Int:
                return std::make_unique<juce::AudioParameterInt> (id, name, juce::roundToInt (info.min), juce::roundToInt (info.max),
                    juce::roundToInt (info.def),
                    juce::AudioParameterIntAttributes()
                        .withStringFromValueFunction ([text] (int v, int) { return text ((float) v); })
                        .withValueFromStringFunction ([value] (const juce::String& s) { return juce::roundToInt (value (s)); })
                        .withAutomatable (automatable));

            case cno::PType::Choice:
            {
                juce::StringArray choices;
                for (const auto& c : info.choices) choices.add (toJuce (c));
                return std::make_unique<juce::AudioParameterChoice> (id, name, choices, juce::roundToInt (info.def),
                    juce::AudioParameterChoiceAttributes().withAutomatable (automatable));
            }

            case cno::PType::Bool:
                return std::make_unique<juce::AudioParameterBool> (id, name, info.def > 0.5f,
                    juce::AudioParameterBoolAttributes()
                        .withStringFromValueFunction ([] (bool on, int) { return juce::String (on ? "On" : "Off"); })
                        .withValueFromStringFunction ([value] (const juce::String& s) { return value (s) > 0.5f; })
                        .withAutomatable (automatable));
        }
        return {};
    }

    bool onMessageThread()
    {
        auto* mm = juce::MessageManager::getInstanceWithoutCreating();
        return mm != nullptr && mm->isThisTheMessageThread();
    }

    // The same without the lock isThisTheMessageThread() takes, for what a host calls on its audio
    // thread: every value it automates is told to the parameter's listeners there. The two thread
    // ids are compared, as JUCE's own currentThreadHasLockedMessageManager() compares them.
    bool onMessageThreadWithoutLocking() noexcept
    {
        auto* mm = juce::MessageManager::getInstanceWithoutCreating();
        return mm != nullptr && mm->getCurrentMessageThread() == juce::Thread::getCurrentThreadId();
    }

    // Whether going from one patch to the other needs the wavetables and samples looked up again.
    bool sameSources (const Patch& a, const Patch& b)
    {
        for (int o = 0; o < cno::kNumOscs; ++o)
            if (a.osc[o].table != b.osc[o].table || a.osc[o].sample != b.osc[o].sample)
                return false;
        return a.userTables == b.userTables;
    }

    // "Osc A", as the parameters are named
    juce::String oscName (int osc)
    {
        return "Osc " + juce::String::charToString ((juce::juce_wchar) ('A' + osc));
    }

    constexpr juce::uint32 kLearnTimeoutMs = 30000;        // learning gives up when no controller moves for this long
    constexpr juce::uint32 kControllerRestMs = 400;        // a controller that has been still this long has finished its move
}

// Hears the parameters' gestures, which is where edits are recorded. (A parameter that simply
// moves, as host automation moves it, is not an edit: see gestureChanged.)
struct CnoidalProcessor::ParamWatcher : public juce::AudioProcessorParameter::Listener
{
    explicit ParamWatcher (CnoidalProcessor& p) : owner (p)
    {
        for (auto* prm : owner.params) prm->addListener (this);
    }

    ~ParamWatcher() override
    {
        for (auto* prm : owner.params) prm->removeListener (this);
    }

    // (JUCE tells its listeners newest first: this one hears of a change before the parameter tree
    // has the new value, so the value is taken from here)
    void parameterValueChanged (int index, float value01) override    { owner.valueMoved (index, value01); }

    void parameterGestureChanged (int index, bool starting) override   { owner.gestureChanged (index, starting); }

    CnoidalProcessor& owner;
};

// Thirty times a second on the message thread: passes on what the MIDI controllers did.
struct CnoidalProcessor::ControllerTimer : public juce::Timer
{
    explicit ControllerTimer (CnoidalProcessor& p) : owner (p)   { startTimerHz (30); }
    ~ControllerTimer() override                                  { stopTimer(); }
    void timerCallback() override
    {
        owner.serviceControllers();
        owner.putSwitchedOnEffectsInRack();
        owner.showPlayedKeys();
        owner.tellAudioUnitHost();
    }

    CnoidalProcessor& owner;
};

// Notes clicked on the on-screen keyboard (message thread) go to the audio thread through a queue
// that takes no lock. (JUCE's own way, processNextMidiBuffer on the audio thread, takes a lock the
// keyboard holds while it is clicked, and adds to the host's MIDI buffer.)
struct CnoidalProcessor::KeyboardFeed : public juce::MidiKeyboardState::Listener
{
    explicit KeyboardFeed (CnoidalProcessor& p) : owner (p)    { owner.keyboardState.addListener (this); }
    ~KeyboardFeed() override                                   { owner.keyboardState.removeListener (this); }

    void handleNoteOn (juce::MidiKeyboardState*, int channel, int note, float velocity) override   { send (channel, note, velocity, true); }
    void handleNoteOff (juce::MidiKeyboardState*, int channel, int note, float velocity) override  { send (channel, note, velocity, false); }

    void send (int channel, int note, float velocity, bool on)
    {
        if (owner.echoingKeys || channel != kClickChannel)      // a note the host played, being shown: not to be played again
            return;
        note = juce::jlimit (0, 127, note);
        // A note-off is never lost: a note-on goes in only while there is room for it and for the
        // note-off of every note sent and not yet let go. (A full queue used to drop whatever came
        // next, a note-off as well, and that note then sounded until the key was clicked again.)
        if (on ? (down[(size_t) note] || owner.keysToAudio.getFreeSpace() < held + 2) : ! down[(size_t) note])
            return;
        const auto scope = owner.keysToAudio.write (1);
        if (scope.blockSize1 <= 0)
            return;
        owner.keysToAudioData[scope.startIndex1] = { (juce::uint8) note, velocity, on, juce::Time::getMillisecondCounter() };
        down[(size_t) note] = on;
        held += on ? 1 : -1;
    }

    CnoidalProcessor& owner;
    std::array<bool, 128> down {};                              // sent on, and not off yet
    int held = 0;
};

// Collects everything one action changes into a single undo step. Made right after stateLock
// has been taken; an action that calls another one that has its own scope is still one step.
struct CnoidalProcessor::EditScope
{
    EditScope (CnoidalProcessor& p, const juce::String& name, const juce::String& key, bool isLoad = false) : owner (p)
    {
        owner.beginEdit (name, key, isLoad);
    }

    ~EditScope()   { owner.endEdit(); }

    CnoidalProcessor& owner;
    JUCE_DECLARE_NON_COPYABLE (EditScope)
};

// =============================================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CnoidalProcessor::createLayout()
{
    // Grouped for hosts that show parameters as a tree. Hosts identify a parameter by its id, so
    // the order here can change between versions without breaking saved automation.
    std::vector<std::pair<std::string, std::unique_ptr<juce::AudioProcessorParameterGroup>>> groups;

    for (const auto& info : cno::paramTable())
    {
        juce::AudioProcessorParameterGroup* group = nullptr;
        for (auto& g : groups)
            if (g.first == info.group) { group = g.second.get(); break; }

        if (group == nullptr)
        {
            const juce::String name = toJuce (info.group);
            groups.emplace_back (info.group, std::make_unique<juce::AudioProcessorParameterGroup> (
                                                 name.toLowerCase().replaceCharacter (' ', '_'), name, " | "));
            group = groups.back().second.get();
        }
        group->addChild (makeParameter (info));
    }

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& g : groups) layout.add (std::move (g.second));
    return layout;
}

CnoidalProcessor::CnoidalProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CnoidalParameters", createLayout()),
      synth (std::make_unique<cno::Engine>())
{
    const auto& table = cno::paramTable();
    params.resize ((size_t) cno::kNumParams);
    raw.resize ((size_t) cno::kNumParams);
    for (int i = 0; i < cno::kNumParams; ++i)
    {
        const juce::String id = toJuce (table[(size_t) i].id);
        params[(size_t) i] = apvts.getParameter (id);
        raw[(size_t) i] = apvts.getRawParameterValue (id);
        jassert (params[(size_t) i] != nullptr && raw[(size_t) i] != nullptr);
    }

    idOfIndex.assign ((size_t) getParameters().size(), -1);
    for (int i = 0; i < cno::kNumParams; ++i)
    {
        const int index = params[(size_t) i]->getParameterIndex();
        if (juce::isPositiveAndBelow (index, (int) idOfIndex.size()))
            idOfIndex[(size_t) index] = i;
    }

    const auto n = (size_t) cno::kNumParams;
    gestureStart.assign (n, 0.0f);
    gestureLast.assign (n, 0.0f);
    gestureOpen.assign (n, 0);
    gestureMoved.assign (n, 0);
    gestureWasModified.assign (n, 0);
    gestureEpoch.assign (n, 0);

    controllerValues = std::make_unique<ControllerValue[]> (n);
    heldIds.reserve (n);
    heldValue.assign (n, 0.0f);
    heldRaw.assign (n, 0.0f);
    heldWrites.assign (n, 0);
    isHeld.assign (n, 0);
    controllerOpen.reserve (n);
    controllerIsOpen.assign (n, 0);
    controllerTouched.assign (n, 0);
    ControllerMap::shared();                        // reads the settings file now, not on the audio thread

    events.resize ((size_t) kMaxEvents);
    watcher = std::make_unique<ParamWatcher> (*this);
    keyboardFeed = std::make_unique<KeyboardFeed> (*this);
    uiScale.store (settings::windowScale());        // a saved session brings its own

    currentResources = resolveResources (current, missing);
    sendPatchToEngine();
    controllerTimer = std::make_unique<ControllerTimer> (*this);
}

// ---------------------------------------------------------------------------------------------
struct MessageThreadHold::Shared
{
    std::mutex lock;
    std::condition_variable changed;
    bool arrived = false, givenUp = false, released = false;
};

bool MessageThreadHold::holdWithin (int milliseconds)
{
    release();
    auto shared = std::make_shared<Shared>();
    const bool posted = juce::MessageManager::callAsync ([shared]
    {
        std::unique_lock<std::mutex> l (shared->lock);
        if (shared->givenUp)
            return;                                 // (it came too late: nobody is waiting for it)
        shared->arrived = true;
        shared->changed.notify_all();
        shared->changed.wait (l, [&] { return shared->released; });
    });
    if (! posted)
        return false;

    std::unique_lock<std::mutex> l (shared->lock);
    if (! shared->changed.wait_for (l, std::chrono::milliseconds (milliseconds), [&] { return shared->arrived; }))
    {
        shared->givenUp = true;
        return false;
    }
    held = std::move (shared);
    return true;
}

void MessageThreadHold::release()
{
    if (held == nullptr)
        return;
    {
        const std::lock_guard<std::mutex> l (held->lock);
        held->released = true;
    }
    held->changed.notify_all();
    held.reset();
}

bool LongCalls::enter()
{
    const std::lock_guard<std::mutex> l (lock);
    if (closed)
        return false;
    ++running;
    return true;
}

void LongCalls::leave()
{
    {
        const std::lock_guard<std::mutex> l (lock);
        --running;
    }
    ended.notify_all();
}

void LongCalls::close()
{
    const std::lock_guard<std::mutex> l (lock);
    closed = true;
}

void LongCalls::waitForRunning()
{
    std::unique_lock<std::mutex> l (lock);
    ended.wait (l, [&] { return running == 0; });
}

CnoidalProcessor::~CnoidalProcessor()
{
    // A host may let go of the plug-in on a thread of its own. The controller timer, the
    // conversation's hand-over, the change broadcaster and the parameter tree all call back on the
    // message thread, and one of them could be in the middle of doing so as the members it uses
    // go. With the message thread held until the last member has gone, none of them is.
    //
    // A call that can take seconds (a long sample being read, see LongCalls) is waited for to its
    // end first, wherever it runs: none starts from here on. Then the message thread is waited for
    // two seconds at most. One that does not come is not handling messages at all (its host is
    // waiting for this thread, or has no message loop), so none of those calls can come either
    // while this goes on without it.
    alive->store (false);                           // (a preset still loading in the background is let go of)
    longCalls.close();
    if (loader != nullptr)
        loader->removeAllJobs (true, 10000);
    if (! juce::MessageManager::existsAndIsCurrentThread())
        longCalls.waitForRunning();                 // (on the message thread, one under way would be below this, on the same thread)
    if (! juce::MessageManager::existsAndIsCurrentThread() && juce::MessageManager::getInstanceWithoutCreating() != nullptr)
        teardownHold.holdWithin (2000);

   #if CNOIDAL_ASSIST
    assist.reset();                                 // its thread reads the preset list and hands sounds to this object
   #endif
    controllerTimer.reset();
    closeControllerGestures (true);                 // (on the message thread, or with it held)
    keyboardFeed.reset();
    watcher.reset();
}

void CnoidalProcessor::showPlayedKeys()
{
    // JUCE keeps every note the keyboard is given in a list that only this empties (it dropped
    // the old ones by the clock alone, and that stops working once a machine has been up for 24.8
    // days: the list then grew with every note, and took longer with each).
    {
        juce::MidiBuffer none;
        keyboardState.processNextMidiBuffer (none, 0, 1, false);
    }
    // more notes came than there was room to show: what is shown starts again from nothing (keys
    // shown down whose note-off was lost would otherwise stay down)
    if (displayKeysLost.exchange (false, std::memory_order_relaxed))
    {
        echoingKeys = true;
        keyboardState.allNotesOff (kEchoChannel);
        echoingKeys = false;
    }
    const auto scope = keysToDisplay.read (keysToDisplay.getNumReady());
    const auto show = [this] (int start, int size)
    {
        for (int i = start; i < start + size; ++i)
        {
            const KeyNote& k = keysToDisplayData[i];
            echoingKeys = true;
            if (k.on) keyboardState.noteOn (kEchoChannel, k.note, juce::jmax (0.01f, k.velocity));
            else      keyboardState.noteOff (kEchoChannel, k.note, k.velocity);
            echoingKeys = false;
        }
    };
    show (scope.startIndex1, scope.blockSize1);
    show (scope.startIndex2, scope.blockSize2);
}

// =============================================================================================
void CnoidalProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth->prepare (sampleRate);
    scratchSize = juce::jmax (1024, samplesPerBlock);
    scratch.assign ((size_t) scratchSize * 2, 0.0f);
    loadSmoothed = 0.0;
    cpuLoad.store (0.0f);
    keysToAudio.read (keysToAudio.getNumReady());               // clicks from before are not played now
    sendPatchToEngine();
}

void CnoidalProcessor::releaseResources()
{
    synth->requestReset();
}

void CnoidalProcessor::reset()
{
    synth->requestReset();
}

bool CnoidalProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

double CnoidalProcessor::getTailLengthSeconds() const
{
    return synth->tailSeconds();
}

void CnoidalProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const auto startTicks = juce::Time::getHighResolutionTicks();
    const int n = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // ---- parameters ----
    auto& target = synth->params();
    for (int i = 0; i < cno::kNumParams; ++i)
        target.v[i] = raw[(size_t) i]->load (std::memory_order_relaxed);

    // What a MIDI controller has just set stays set until the parameter itself has caught up
    // (that happens on the message thread, a moment later), or until something else moves the
    // parameter: automation or a restored state must not be held off for good where the message
    // thread is not running (an offline render, a host with no window).
    //
    // The message thread passing on an earlier value of the same controller is not something
    // else: a value that came while it was doing so used to be let go for that earlier one, which
    // then played until the next tick (a learned filter type or wave stepped back for up to
    // 33 ms). Its writes are told apart (see ControllerValue): one that is under way, or that has
    // been made since the controller moved and left the parameter as it is now, keeps the hold.
    // (The parameter is read first: it is written between `writing` going up and the count.)
    for (size_t k = 0; k < heldIds.size();)
    {
        const int id = heldIds[k];
        const auto at = (size_t) id;
        auto& c = controllerValues[at];
        bool moved = false;
        if (const float now = raw[at]->load (std::memory_order_acquire); ! juce::exactlyEqual (now, heldRaw[at]))
        {
            if (c.writing.load (std::memory_order_acquire))
            {
                // (what it leaves is looked at in the next block)
            }
            else if (const juce::uint32 writes = c.writes.load (std::memory_order_acquire);
                     writes != heldWrites[at] && juce::exactlyEqual (now, c.wrote.load (std::memory_order_relaxed)))
            {
                heldRaw[at] = now;
                heldWrites[at] = writes;
            }
            else
            {
                moved = true;                               // automation, a restored state, the panel
                target.v[id] = now;
                // ... and newer than the controller's value waiting to be passed on, which the
                // message thread and a saved state then leave out (they used to put it back)
                c.superseded.store (c.posted.load (std::memory_order_acquire), std::memory_order_release);
            }
        }
        if (moved || c.taken.load (std::memory_order_acquire) == c.posted.load (std::memory_order_relaxed))
        {
            isHeld[(size_t) id] = 0;
            heldIds[k] = heldIds.back();
            heldIds.pop_back();
        }
        else
        {
            target.v[id] = heldValue[(size_t) id];
            ++k;
        }
    }
    const bool mpe = target.v[cno::pid::MpeOn] > 0.5f;

    // ---- transport ----
    cno::Transport transport;
    if (auto* head = getPlayHead())
    {
        if (const auto position = head->getPosition())
        {
            // (a host has been known to hand over numbers that are not numbers; they are not used)
            if (const auto bpm = position->getBpm(); bpm.hasValue() && std::isfinite (*bpm) && *bpm > 1.0)
            {
                lastBpm = *bpm;
                hostTempoSeen = true;
            }
            if (const auto ppq = position->getPpqPosition(); ppq.hasValue() && std::isfinite (*ppq))
            {
                transport.ppq = *ppq;
                transport.playing = position->getIsPlaying();
            }
        }
    }
    // A host that has given a tempo keeps its last one; with none (the standalone app) the
    // tempo is the one set in the window.
    transport.bpm = hostTempoSeen ? lastBpm : (double) ownTempo.load (std::memory_order_relaxed);
    transportRunning.store (transport.playing, std::memory_order_relaxed);

    // ---- audio ----
    // Stereo renders straight into the host's buffer. Mono (or no output at all) renders into
    // our own buffers a piece at a time and is folded down. Rendered up to a sample at a time, as
    // the events allow (see push): `pos` is how far it has got, `ev` the first event not played.
    const bool direct = numChannels >= 2;
    const double sr = getSampleRate() > 0.0 ? getSampleRate() : 48000.0;
    int pos = 0, ev = 0, numEvents = 0;

    const auto renderTo = [&] (int end)
    {
        while (pos < end)
        {
            const int len = direct ? end - pos : juce::jmin (end - pos, scratchSize);
            if (len <= 0)
                break;                                            // not prepared

            int evEnd = ev;
            while (evEnd < numEvents && events[(size_t) evEnd].offset < pos + len)
                events[(size_t) evEnd++].offset -= pos;

            float* l = direct ? buffer.getWritePointer (0) + pos : scratch.data();
            float* r = direct ? buffer.getWritePointer (1) + pos : scratch.data() + scratchSize;
            synth->process (l, r, len, events.data() + ev, evEnd - ev, transport);

            if (! direct && numChannels == 1)
            {
                float* out = buffer.getWritePointer (0) + pos;
                for (int i = 0; i < len; ++i) out[i] = 0.5f * (l[i] + r[i]);
            }

            if (transport.playing)
                transport.ppq += (double) len * transport.bpm / (60.0 * sr);
            pos += len;
            ev = evEnd;
        }
    };
    // What is left of the list (events at the place rendered to, or all of them in a block of no
    // samples), played in a block of no samples, and the list empty again.
    const auto playRest = [&]
    {
        if (ev < numEvents)
        {
            for (int i = ev; i < numEvents; ++i)
                events[(size_t) i].offset = 0;
            synth->process (scratch.data(), scratch.data() + scratchSize, 0, events.data() + ev, numEvents - ev, transport);
        }
        numEvents = ev = 0;
    };

    // ---- MIDI ----
    // The list holds kMaxEvents. When it is full, the sound is played up to where the next event
    // falls, with what the list holds, and the list starts again: no event that stops a note is
    // lost however many come in one block. (They were dropped past 4096: a note-off after 4096
    // others in one block never came, and its note played on for good.) A flood of anything else
    // (controller data, notes) is cut off at kMaxOptionalEvents a block, as before, so that the
    // work a block takes stays within bounds. No allocation, lock or wait: the list is the one
    // made with the processor.
    int optional = 0;
    auto push = [&] (int offset, cno::Event::Type type, int channel, int number, float v, bool essential)
    {
        if (! essential && optional >= kMaxOptionalEvents)
            return;
        const int at = juce::jlimit (pos, juce::jmax (pos, n - 1), offset);     // (in order, and never before what has been played)
        if (numEvents >= kMaxEvents)
        {
            renderTo (at);
            playRest();
        }
        optional += essential ? 0 : 1;
        auto& e = events[(size_t) numEvents++];
        e.offset = at;
        e.type = type;
        e.channel = (uint8_t) juce::jlimit (0, 15, channel);
        e.number = (uint8_t) juce::jlimit (0, 127, number);
        e.value = v;
    };

    // notes clicked on the on-screen keyboard, at the start of the block (but not the clicks of a
    // while when nothing was played: they used to come out all at once when the host started again)
    {
        const auto scope = keysToAudio.read (keysToAudio.getNumReady());
        const juce::uint32 now = juce::Time::getMillisecondCounter();
        const auto take = [&] (int start, int size)
        {
            for (int i = start; i < start + size; ++i)
            {
                const KeyNote& k = keysToAudioData[i];
                if (k.on && now - k.when > kStaleClickMs)
                    continue;
                push (0, k.on ? cno::Event::NoteOn : cno::Event::NoteOff, 0, k.note, k.velocity, ! k.on);
            }
        };
        take (scope.startIndex1, scope.blockSize1);
        take (scope.startIndex2, scope.blockSize2);
    }

    // and the notes the host plays are shown on it (on the message thread, a moment later)
    const auto showKey = [this] (int note, float velocity, bool on)
    {
        const auto scope = keysToDisplay.write (1);
        if (scope.blockSize1 > 0)
            keysToDisplayData[scope.startIndex1] = { (juce::uint8) juce::jlimit (0, 127, note), velocity, on, 0 };
        else
            displayKeysLost.store (true, std::memory_order_relaxed);
    };

    for (const auto meta : midi)
    {
        if (meta.numBytes > 3)                                    // system exclusive: nothing for us
            continue;
        const auto msg = meta.getMessage();
        const int ch = msg.getChannel() - 1, at = meta.samplePosition;

        if (msg.isNoteOn())                 { push (at, cno::Event::NoteOn, ch, msg.getNoteNumber(), msg.getFloatVelocity(), false); showKey (msg.getNoteNumber(), msg.getFloatVelocity(), true); }
        else if (msg.isNoteOff())           { push (at, cno::Event::NoteOff, ch, msg.getNoteNumber(), msg.getFloatVelocity(), true); showKey (msg.getNoteNumber(), 0.0f, false); }
        else if (msg.isPitchWheel())
        {
            const int w = msg.getPitchWheelValue() - 8192;
            push (at, cno::Event::PitchBend, ch, 0, w >= 0 ? (float) w / 8191.0f : (float) w / 8192.0f, false);
        }
        else if (msg.isChannelPressure())   push (at, cno::Event::ChannelPressure, ch, 0, (float) msg.getChannelPressureValue() / 127.0f, false);
        else if (msg.isAftertouch())        push (at, cno::Event::PolyPressure, ch, msg.getNoteNumber(), (float) msg.getAfterTouchValue() / 127.0f, false);
        else if (msg.isController())
        {
            const int cc = msg.getControllerNumber();
            const float v = (float) msg.getControllerValue() / 127.0f;
            if (! controllerMoved (cc, v, target, mpe))               // a learned controller moves its parameter and nothing else
                push (at, cno::Event::Controller, ch, cc, v, cc == 64 || cc == 120 || cc == 121 || cc == 123);
        }
    }
    midi.clear();

    // ---- the rest of the block ----
    renderTo (n);
    playRest();                                                   // (a block of no samples can still carry a note-off)

    if (pos < n)
        buffer.clear (pos, n - pos);
    for (int c = 2; c < numChannels; ++c)
        buffer.clear (c, 0, n);

    // ---- CPU meter ----
    if (n > 0)
    {
        const double seconds = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - startTicks);
        const double load = seconds * sr / (double) n;
        loadSmoothed += (load - loadSmoothed) * (load > loadSmoothed ? 0.3 : 0.02);
        cpuLoad.store ((float) loadSmoothed, std::memory_order_relaxed);
    }
}

void CnoidalProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    keysToAudio.read (keysToAudio.getNumReady());               // clicked notes are not played while bypassed

    // The engine keeps the pedal, the bend and the wheel through its reset (the player's hands have
    // not moved), so what they do while it is bypassed is passed on to it, and nothing else: a
    // pedal let go here would sustain every note after the bypass, and a bend let go bend them.
    int numEvents = 0;
    cno::Transport still;
    still.bpm = hostTempoSeen ? lastBpm : (double) ownTempo.load (std::memory_order_relaxed);
    for (const auto meta : midi)
    {
        if (meta.numBytes > 3)
            continue;
        if (numEvents >= kMaxEvents)                             // (full: what it holds goes now, so that a pedal let go is never lost)
        {
            synth->process (scratch.data(), scratch.data() + scratchSize, 0, events.data(), numEvents, still);
            numEvents = 0;
        }
        const auto msg = meta.getMessage();
        const bool wheel = msg.isController() && msg.getControllerNumber() == 1 && ControllerMap::shared().paramFor (1) < 0;   // (not one learned for a parameter)
        // ("reset all controllers", 121, puts those three back to rest: the other way a pedal is let go)
        const bool resetControllers = msg.isController() && msg.getControllerNumber() == 121;
        if (! (msg.isPitchWheel() || wheel || resetControllers || msg.isSustainPedalOn() || msg.isSustainPedalOff()))
            continue;
        auto& e = events[(size_t) numEvents++];
        e = {};
        e.channel = (uint8_t) juce::jlimit (0, 15, msg.getChannel() - 1);
        if (msg.isPitchWheel())
        {
            const int w = msg.getPitchWheelValue() - 8192;
            e.type = cno::Event::PitchBend;
            e.value = w >= 0 ? (float) w / 8191.0f : (float) w / 8192.0f;
        }
        else
        {
            e.type = cno::Event::Controller;
            e.number = (uint8_t) msg.getControllerNumber();
            e.value = (float) msg.getControllerValue() / 127.0f;
        }
    }
    midi.clear();
    buffer.clear();
    // Nothing is left over when the bypass ends: no hanging note, and no delay or reverb tail from
    // before it either (the engine does not run in between, so its echoes would wait there).
    synth->requestReset();
    if (numEvents > 0)
        synth->process (scratch.data(), scratch.data() + scratchSize, 0, events.data(), numEvents, still);
    cpuLoad.store (0.0f, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* CnoidalProcessor::createEditor()
{
    return createCnoidalEditor (*this);
}

// =============================================================================================
// Parameters and patch
// =============================================================================================
void CnoidalProcessor::setValue (int id, float realValue)
{
    auto& p = param (id);
    const float norm = p.convertTo0to1 (realValue);
    if (std::abs (norm - p.getValue()) < 1.0e-7f)
        return;
    p.beginChangeGesture();
    p.setValueNotifyingHost (norm);
    keepExactly (id, realValue);
    p.endChangeGesture();
}

// The host is given a parameter as a position from 0 to 1, and the value read back from that
// position can differ from the value by a hair (2000 Hz came back as 2000.00012, and again
// differently after the next save and load). The value itself is what the sound holds.
void CnoidalProcessor::putValue (int id, float realValue)
{
    auto& prm = param (id);
    const float norm = prm.convertTo0to1 (realValue);
    if (! juce::exactlyEqual (norm, prm.getValue()))
        prm.setValueNotifyingHost (norm);
    keepExactly (id, realValue);
}

void CnoidalProcessor::keepExactly (int id, float realValue)
{
    const auto& info = cno::paramInfo (id);
    if (info.type == cno::PType::Float && std::isfinite (realValue))
        raw[(size_t) id]->store (juce::jlimit (info.min, info.max, realValue), std::memory_order_relaxed);
}

Patch CnoidalProcessor::patch() const
{
    const juce::ScopedLock sl (patchLock);
    return current;
}

juce::String CnoidalProcessor::currentPatchName() const
{
    const juce::ScopedLock sl (patchLock);
    return current.name;
}

std::shared_ptr<const cno::Resources> CnoidalProcessor::resources() const
{
    const juce::ScopedLock sl (patchLock);
    return currentResources;
}

juce::String CnoidalProcessor::missingSample (int osc) const
{
    const juce::ScopedLock sl (patchLock);
    return missing[juce::jlimit (0, cno::kNumOscs - 1, osc)];
}

void CnoidalProcessor::markModified()
{
    edited();
    modified.store (true);
    patchChanged.sendChangeMessage();
    if (onMessageThread())
        tellHostStateChanged();
}

// A change to the sound that is not a parameter: a route, a shape, a wavetable, a name. VST3 and
// CLAP hosts are told by the "state changed" notice. JUCE's Audio Unit wrapper passes that notice
// to nobody (it acts only on latency, parameter-list and program changes), so an AU host such as
// Logic would not know the project had changed. There it goes as a program change, which the
// wrapper sends on as the ClassInfo and PresentPreset notices; at most twice a second, as a drag
// can change the sound at every move.
void CnoidalProcessor::tellHostStateChanged()
{
    updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    if (wrapperType == wrapperType_AudioUnit)
        audioUnitHostToTell = true;
}

void CnoidalProcessor::tellAudioUnitHost()
{
    const juce::uint32 now = juce::Time::getMillisecondCounter();
    if (! audioUnitHostToTell || now - audioUnitHostToldAt < 500)
        return;
    audioUnitHostToTell = false;
    audioUnitHostToldAt = now;
    updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true).withProgramChanged (true));
}

void CnoidalProcessor::sendPatchToEngine()
{
    const juce::ScopedLock state (stateLock);
    cno::ModMatrix matrix;
    cno::LfoShapes shapes;
    cno::FxRack rack;
    std::shared_ptr<const cno::Resources> res;
    {
        const juce::ScopedLock sl (patchLock);
        matrix = current.matrix;
        shapes = current.lfos;
        rack = current.fxRack;
        res = currentResources;
    }
    synth->setModMatrix (matrix);
    synth->setLfoShapes (shapes);
    synth->setFxRack (rack);
    synth->setResources (withPreview (std::move (res)));
    syncTuning();
}

void CnoidalProcessor::setModMatrix (const cno::ModMatrix& m)
{
    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, "Modulation", "matrix");
    {
        const juce::ScopedLock sl (patchLock);
        current.matrix = m;
    }
    synth->setModMatrix (m);
    markModified();
}

void CnoidalProcessor::setLfoShape (int lfo, const cno::LfoShape& shape)
{
    if (! juce::isPositiveAndBelow (lfo, cno::kNumLfos) || shape.numPoints < 2)
        return;
    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, "LFO " + juce::String (lfo + 1) + " Shape", "lfo" + juce::String (lfo));
    cno::LfoShapes shapes;
    {
        const juce::ScopedLock sl (patchLock);
        current.lfos.shape[lfo] = shape;
        shapes = current.lfos;
    }
    synth->setLfoShapes (shapes);
    markModified();
}

void CnoidalProcessor::setSeqPattern (int seq, const cno::SeqPattern& pattern)
{
    if (! juce::isPositiveAndBelow (seq, cno::kNumSeqs))
        return;
    // Held to what a saved pattern may hold (values -1..1, chances 0..1), as one read from a
    // file is: a value that is not a number would otherwise reach the engine.
    cno::SeqPattern safe = pattern;
    for (int i = 0; i < cno::kMaxSeqSteps; ++i)
    {
        safe.value[i] = std::isfinite (safe.value[i]) ? juce::jlimit (-1.0f, 1.0f, safe.value[i]) : 0.0f;
        safe.chance[i] = std::isfinite (safe.chance[i]) ? juce::jlimit (0.0f, 1.0f, safe.chance[i]) : 1.0f;
    }
    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, "Seq " + juce::String (seq + 1) + " Pattern", "seq" + juce::String (seq));
    cno::LfoShapes shapes;
    {
        const juce::ScopedLock sl (patchLock);
        current.lfos.seq[seq] = safe;
        shapes = current.lfos;
    }
    synth->setLfoShapes (shapes);
    markModified();
}

void CnoidalProcessor::setFxRack (const cno::FxRack& rack, const juce::String& editName)
{
    if (! rack.isValid())
        return;
    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, editName, "fx");
    cno::FxRack before;
    {
        const juce::ScopedLock sl (patchLock);
        before = current.fxRack;
        current.fxRack = rack;
    }
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
        if (before.contains (fx) != rack.contains (fx))
            setValue (cno::fxOnParam (fx), rack.contains (fx) ? 1.0f : 0.0f);
    synth->setFxRack (rack);
    markModified();
}

void CnoidalProcessor::putSwitchedOnEffectsInRack()
{
    if (! onMessageThread() || loading.load() || restoring.load())
        return;
    // (a whole sound being put in place on another thread holds this: then it waits for the next tick)
    const juce::ScopedTryLock state (stateLock);
    if (! state.isLocked())
        return;

    cno::FxRack rack;
    {
        const juce::ScopedLock sl (patchLock);
        rack = current.fxRack;
    }
    float switches[cno::kNumParams] {};
    for (int fx = 0; fx < cno::Fx::Count; ++fx)
        switches[cno::fxOnParam (fx)] = value (cno::fxOnParam (fx));

    cno::FxRack next = rack;
    for (int u = 0; u < cno::Fx::Count; ++u)
    {
        const int fx = cno::fxUsualOrder()[u];
        if (switches[cno::fxOnParam (fx)] > 0.5f && ! next.contains (fx))
            next = cno::FxRack::adding (next, fx, switches);
    }
    if (next == rack || ! next.isValid())
        return;

    {
        const juce::ScopedLock sl (patchLock);
        current.fxRack = next;
    }
    synth->setFxRack (next);
    patchChanged.sendChangeMessage();
}

void CnoidalProcessor::setOwnTempo (float bpm) noexcept
{
    if (std::isfinite (bpm))
        ownTempo.store (juce::jlimit (kMinTempo, kMaxTempo, std::round (bpm * 10.0f) / 10.0f), std::memory_order_relaxed);
}

void CnoidalProcessor::setMacroName (int macro, const juce::String& name)
{
    if (! juce::isPositiveAndBelow (macro, cno::kNumMacros))
        return;
    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, "Macro " + juce::String (macro + 1) + " Name", "macroName" + juce::String (macro));
    {
        const juce::ScopedLock sl (patchLock);
        const juce::String clean = withSurrogatesJoined (name).trim().substring (0, 24);
        current.macroName[macro] = clean.isEmpty() ? "MACRO " + juce::String (macro + 1) : clean;
    }
    markModified();
}

void CnoidalProcessor::setPatchInfo (const juce::String& author, const juce::String& notes)
{
    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, "Author and Notes", "info");
    {
        const juce::ScopedLock sl (patchLock);
        current.author = withSurrogatesJoined (author);     // (typed text: see joinSurrogates)
        current.notes = withSurrogatesJoined (notes);
    }
    markModified();
}

// ---------------------------------------------------------------------------------------------
juce::String CnoidalProcessor::setOscTable (int osc, const juce::String& reference)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    if (! juce::isPositiveAndBelow (osc, cno::kNumOscs))
        return "No such oscillator.";

    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, oscName (osc) + " Wavetable", "table" + juce::String (osc));
    Patch p = patch();

    const bool known = reference.startsWith ("user:")    ? p.userTables.count (reference.substring (5)) > 0
                     : reference.startsWith ("factory:") ? cno::findFactoryTable (reference.substring (8).toStdString()) >= 0
                                                         : false;
    if (! known)
        return "Wavetable not found: " + reference.fromFirstOccurrenceOf (":", false, false);

    p.osc[osc].table = reference;
    pruneUserTables (p);
    juce::String problems[cno::kNumOscs];
    auto res = resolveResources (p, problems);
    {
        const juce::ScopedLock sl (patchLock);
        current.osc[osc].table = reference;
        current.userTables = p.userTables;
        currentResources = res;
    }
    synth->setResources (withPreview (std::move (res)));
    markModified();
    return {};
}

juce::String CnoidalProcessor::importWavetable (int osc, const juce::File& file)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    if (! juce::isPositiveAndBelow (osc, cno::kNumOscs))
        return "No such oscillator.";

    juce::String error;
    auto table = Library::instance().tableFromFile (file, error);
    if (table == nullptr)
        return error.isEmpty() ? "Could not read " + file.getFileName() : error;

    juce::String name = file.getFileNameWithoutExtension().trim().substring (0, 48);
    if (name.isEmpty()) name = "Imported";

    return applyUserTable (osc, name, std::move (table));
}

void CnoidalProcessor::importWavetableSoon (int osc, const juce::File& file, std::function<void (const juce::String&)> then)
{
    if (! juce::isPositiveAndBelow (osc, cno::kNumOscs))
    {
        if (then) then ("No such oscillator.");
        return;
    }

    juce::String name = file.getFileNameWithoutExtension().trim().substring (0, 48);
    if (name.isEmpty()) name = "Imported";

    // What the oscillator played, and in which sound, when the import was asked for. The file may
    // take seconds to read (32 MB from a slow disk), and the table used to go into whatever was
    // there by then: the other side after a click on B, the next preset, a fresh Init, a project
    // the host had just restored.
    const int request = ++tableImports[osc];
    const int epoch = stateEpoch.load(), slot = compareAt.load();
    juce::String tableWas;
    {
        const juce::ScopedLock sl (patchLock);
        tableWas = current.osc[osc].table;
    }

    std::weak_ptr<std::atomic<bool>> stillHere = alive;
    loaderPool().addJob ([this, osc, file, name, stillHere, then, request, epoch, slot, tableWas]
    {
        auto read = Library::instance().importTableFile (file);             // the slow part, off the message thread
        juce::MessageManager::callAsync ([this, osc, file, name, stillHere, then, request, epoch, slot, tableWas, imported = std::move (read)]
        {
            const auto here = stillHere.lock();
            if (here == nullptr || ! here->load())
                return;
            juce::String problem = imported.error;
            if (imported.table != nullptr)
            {
                juce::String tableNow;
                {
                    const juce::ScopedLock sl (patchLock);
                    tableNow = current.osc[osc].table;
                }
                if (request != tableImports[osc])
                    problem = {};                                   // another import into this oscillator came after it: that one is put in
                else if (epoch != stateEpoch.load() || slot != compareAt.load() || tableNow != tableWas)
                {
                    const juce::File folder = Library::wavetableDir();
                    const bool listed = imported.kept != juce::File() || file.isAChildOf (folder) || folder.getChildFile (file.getFileName()).existsAsFile();
                    problem = "The sound changed while " + file.getFileName() + " was being read, so it was not put in"
                            + juce::String (listed ? ": it is under Source > User" : "");
                }
                else
                    problem = applyUserTable (osc, name, imported.table);
            }
            if (then) then (problem);
        });
    });
}

juce::String CnoidalProcessor::applyUserTable (int osc, const juce::String& name, cno::WavetablePtr table)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    if (! juce::isPositiveAndBelow (osc, cno::kNumOscs))
        return "No such oscillator.";
    if (table == nullptr)
        return "There is no wavetable to use.";

    juce::String clean = withSurrogatesJoined (name).trim().substring (0, 48).trim();
    if (clean.isEmpty()) clean = "My Wavetable";

    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, oscName (osc) + " Wavetable", "table" + juce::String (osc));
    {
        // every oscillator that plays a table of this name gets the new one
        const juce::ScopedLock sl (patchLock);
        current.userTables[clean] = std::move (table);
    }
    return setOscTable (osc, "user:" + clean);
}

void CnoidalProcessor::previewTable (int osc, cno::WavetablePtr table)
{
    if (! juce::isPositiveAndBelow (osc, cno::kNumOscs))
        return;

    const juce::ScopedLock state (stateLock);
    if (table == nullptr && previewing == nullptr)
        return;
    previewOsc = osc;
    previewing = std::move (table);
    synth->setResources (withPreview (resources()));
}

cno::WavetablePtr CnoidalProcessor::previewedTable (int osc) const
{
    const juce::ScopedLock state (stateLock);
    return osc == previewOsc ? previewing : nullptr;
}

std::shared_ptr<const cno::Resources> CnoidalProcessor::withPreview (std::shared_ptr<const cno::Resources> res) const
{
    if (previewing == nullptr || res == nullptr)
        return res;
    auto copy = std::make_shared<cno::Resources> (*res);
    copy->table[previewOsc] = previewing;
    return copy;
}

juce::String CnoidalProcessor::setOscSample (int osc, const juce::String& reference, bool adoptRootAndLoop)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    if (! juce::isPositiveAndBelow (osc, cno::kNumOscs))
        return "No such oscillator.";

    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, oscName (osc) + " Sample", "sample" + juce::String (osc));
    Patch p = patch();
    p.osc[osc].sample = reference;

    juce::String problems[cno::kNumOscs];
    auto res = resolveResources (p, problems);
    const cno::SamplePtr sample = res->sample[osc];
    if (sample == nullptr || problems[osc].isNotEmpty()
         || (reference.startsWith ("factory:") && cno::findFactorySample (reference.substring (8).toStdString()) < 0))
        return "Could not load " + (problems[osc].isNotEmpty() ? problems[osc] : reference.fromFirstOccurrenceOf (":", false, false));

    {
        const juce::ScopedLock sl (patchLock);
        current.osc[osc].sample = reference;
        currentResources = res;
        for (int o = 0; o < cno::kNumOscs; ++o) missing[o] = problems[o];
    }
    synth->setResources (withPreview (std::move (res)));

    if (adoptRootAndLoop)
    {
        // play the new sample the way it was made to be played
        setValue (cno::oscParam (osc, cno::OscP::SmpRoot), sample->rootNote);
        setValue (cno::oscParam (osc, cno::OscP::SmpLoop), (float) (sample->loopable ? cno::LoopMode::Forward : cno::LoopMode::OneShot));
        setValue (cno::oscParam (osc, cno::OscP::SmpLoopStart), 0.0f);
        setValue (cno::oscParam (osc, cno::OscP::SmpLoopEnd), 1.0f);
    }
    markModified();
    return {};
}

juce::String CnoidalProcessor::importSample (int osc, const juce::File& file)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    // read first, then keep a copy in the samples folder, which is where the sound names it from
    juce::String error;
    const auto sample = Library::instance().sampleFromFile (file, error);
    if (sample == nullptr)
        return error.isEmpty() ? "Could not read " + file.getFileName() : error;
    const juce::File kept = Library::keepSample (file, error, sample.get());
    if (kept == juce::File())
        return error;
    if (whileImportingForTests)
        whileImportingForTests();
    // The file the sound was missing, found again (the menu's "Find <name>..."), is the sample the
    // sound was made with: its root note and loop stay as the sound has them. They were set to
    // the file's own, as for a new sample, and the sound came back at another pitch, without its loop.
    const juce::String lost = missingSample (osc);
    const bool foundAgain = lost.isNotEmpty() && file.getFileName().equalsIgnoreCase (lost);
    // (a copy that is not in the samples folder after all names nothing: taken as a sample, an
    // empty name played Analog Strings and the import said it had worked)
    const juce::String reference = Library::sampleReference (kept);
    if (reference.isEmpty())
        return "Could not keep " + file.getFileName() + " in " + Library::sampleDir().getFullPathName();
    return setOscSample (osc, reference, ! foundAgain);
}

// =============================================================================================
// State and presets
// =============================================================================================
juce::var CnoidalProcessor::stateToVar (bool forSession) const
{
    // A host may save from a thread of its own while a preset is loading: the whole change is
    // waited for, so the parameters and the patch saved always belong together.
    const juce::ScopedLock state (stateLock);
    float values[cno::kNumParams];
    for (int i = 0; i < cno::kNumParams; ++i)
        values[i] = valueForState (i);

    // From a copy, so that patchLock is not held while the sound's wavetables are packed (most of
    // a second with three large ones): the end of a gesture reads the patch inside JUCE's lock on
    // its parameter (addEdit), and would keep a host that automates that parameter waiting.
    juce::var root = patch().toVar (values);

    if (forSession)
    {
        auto* session = new juce::DynamicObject();
        session->setProperty ("modified", modified.load());
        {
            const juce::ScopedLock sl (patchLock);
            session->setProperty ("userPreset", origin.isUser());
            session->setProperty ("origin", origin.text());         // (older versions read userPreset, and pass this by)
        }
        session->setProperty ("uiScale", (double) uiScale.load());
        session->setProperty ("uiTab", uiTab.load());
        session->setProperty ("uiOpenOsc", uiOpenOsc.load());
        session->setProperty ("uiKeyboardOctave", uiKeyboardOctave.load());
        session->setProperty ("tempo", (double) ownTempo.load());
        // (the tuning is the sound's, and goes with it: Patch::tuning)
        if (otherSound != nullptr)
        {
            // the sound on the other side of A/B, whole, as a preset holds it
            auto* compare = new juce::DynamicObject();
            compare->setProperty ("playing", compareName (compareAt.load()));
            compare->setProperty ("other", otherSound->patch.toVar (otherSound->values.data()));
            compare->setProperty ("otherUser", otherSound->origin.isUser());
            compare->setProperty ("otherOrigin", otherSound->origin.text());
            compare->setProperty ("otherModified", otherSound->modified);
            session->setProperty ("compare", juce::var (compare));
        }
        root.getDynamicObject()->setProperty ("session", juce::var (session));
    }
    return root;
}

juce::String CnoidalProcessor::applyState (const juce::var& data, bool isPreset, const Naming* naming, TuningOnLoad tuningOnLoad)
{
    Patch p;
    float values[cno::kNumParams];
    juce::String error;
    if (! Patch::fromVar (data, p, values, error))
        return error;
    if (naming != nullptr)
    {
        // held to the length they are read back with (Patch::fromVar), as the preset list holds a
        // file's name: a file named longer was no longer that preset once the project was reopened
        p.name = naming->name.substring (0, Patch::kMaxNameLength);
        if (! naming->keepCategory)
            p.category = naming->category.substring (0, Patch::kMaxNameLength);
    }
    applySound (std::move (p), values, data, isPreset, naming, tuningOnLoad);
    return {};
}

void CnoidalProcessor::applySound (Patch p, const float* values, const juce::var& data, bool isPreset, const Naming* naming,
                                   TuningOnLoad tuningOnLoad)
{
    // The tuning it plays in: its own, or the one already set where the player keeps theirs (or
    // the sound is ASK's). A project saved before sounds carried a tuning kept it in "session".
    const bool keepTuning = isPreset && (tuningOnLoad == TuningOnLoad::current || (tuningOnLoad == TuningOnLoad::unlessKept && keepsTuning()));
    if (! isPreset && ! data.hasProperty ("tuning"))
        p.tuning = SoundTuning::fromVar (data["session"]["tuning"]);

    // Find the wavetables and samples first (that can take a moment), so the switch itself is quick.
    juce::String problems[cno::kNumOscs];
    pruneUserTables (p);
    auto res = resolveResources (p, problems);

    const juce::ScopedLock state (stateLock);
    std::optional<EditScope> scope;
    if (isPreset)
        scope.emplace (*this, "Load", "load", true);    // a session coming back is not a step to undo

    const bool recording = editActive.load();
    float before[cno::kNumParams];
    for (int i = 0; i < cno::kNumParams; ++i)
        before[i] = value (i);

    loading.store (true);
    ++stateEpoch;
    previewing = nullptr;
    synth->requestPanic();                              // notes of the old sound do not morph into the new one
    const TuningFiles tuningBefore = tuningFiles;
    {
        const juce::ScopedLock sl (patchLock);
        if (keepTuning)
            p.tuning = current.tuning;
        current = std::move (p);
        currentResources = std::move (res);
        for (int o = 0; o < cno::kNumOscs; ++o) missing[o] = problems[o];
    }
    sendPatchToEngine();                                // (and its tuning: one that cannot be used now is let go)

    for (int i = 0; i < cno::kNumParams; ++i)
    {
        // MPE is about the controller in front of you, not about the sound: a preset leaves it
        // alone, a saved session brings it back
        if (isPreset && (i == cno::pid::MpeOn || i == cno::pid::MpeBend))
            continue;

        putValue (i, values[i]);
    }
    forgetControllerValues();

    bool wasModified = false;
    PresetOrigin from;                                  // (a session says where its sound came from; a preset, its naming)
    if (! isPreset)
    {
        const juce::var session = data["session"];
        if (session.isObject())
        {
            wasModified = (bool) session.getProperty ("modified", false);
            from = PresetOrigin::fromText (session.getProperty ("origin", {}).toString(),
                                           PresetOrigin::from ((bool) session.getProperty ("userPreset", false) ? PresetOrigin::Kind::user
                                                                                                                  : PresetOrigin::Kind::factory));
            uiScale.store ((float) numberFrom (session.getProperty ("uiScale", 1.0), 1.0, 0.5, 3.0));
            uiTab.store (intFrom (session.getProperty ("uiTab", 0), 0, 0, kNumPages - 1));
            uiOpenOsc.store (intFrom (session.getProperty ("uiOpenOsc", -1), -1, -1, cno::kNumOscs - 1));
            uiKeyboardOctave.store (intFrom (session.getProperty ("uiKeyboardOctave", 0), 0, -kKeyboardOctaveLimit, kKeyboardOctaveLimit));
            setOwnTempo ((float) numberFrom (session.getProperty ("tempo", kDefaultTempo), kDefaultTempo, kMinTempo, kMaxTempo));
        }

        // A/B: the other side comes back too; one that cannot be read is let go, and A plays
        // (and setStateInformation keeps the state as it came, so that saving does not lose it)
        setOtherSound (nullptr);
        compareAt.store (0);
        otherSideRefused = false;
        const juce::var compare = session.isObject() ? session["compare"] : juce::var();
        if (compare.isObject())
        {
            otherSideRefused = true;
            auto kept = std::make_shared<KeptSound>();
            kept->values.resize ((size_t) cno::kNumParams);
            juce::String ignored;
            if (Patch::fromVar (compare["other"], kept->patch, kept->values.data(), ignored))
            {
                // (in a project saved before sounds carried a tuning, the one in "session" was the
                // project's: both sides played in it, so the side kept for later has it too)
                if (! data.hasProperty ("tuning") && ! compare["other"].hasProperty ("tuning"))
                    kept->patch.tuning = SoundTuning::fromVar (session["tuning"]);
                pruneUserTables (kept->patch);
                kept->origin = PresetOrigin::fromText (compare.getProperty ("otherOrigin", {}).toString(),
                                                       PresetOrigin::from ((bool) compare.getProperty ("otherUser", false) ? PresetOrigin::Kind::user
                                                                                                                             : PresetOrigin::Kind::factory));
                kept->modified = (bool) compare.getProperty ("otherModified", false);
                setOtherSound (std::move (kept));
                compareAt.store (compare.getProperty ("playing", "A").toString() == "B" ? 1 : 0);
                otherSideRefused = false;
            }
        }
    }

    {
        const juce::ScopedLock sl (patchLock);
        origin = naming != nullptr ? naming->origin : from;
    }
    modified.store (wasModified);
    loading.store (false);

    if (recording)
        for (int i = 0; i < cno::kNumParams; ++i)
            if (const float now = value (i); ! juce::exactlyEqual (before[i], now))
                noteParamChange (i, before[i], now);
    if (! isPreset)
        clearHistory();

    patchChanged.sendChangeMessage();

    // The host is told of a preset too: a sound that differs only in its routing, wavetables or
    // name is still a change to the project, and its name is the program's name. (Hosts expect
    // this on the message thread.) Not of a session it restores: that is the host's own state, and
    // VST3 and CLAP hosts would mark the project as changed the moment it opens.
    if (isPreset && onMessageThread())
        updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true).withProgramChanged (true));

    juce::StringArray notices;

    // A preset that changes a tuning the player has set (the lock being off) says so, and how to
    // keep one's own: browsing from a scale to a sound that has none put twelve equal steps back
    // without a word (docs/design-preset-tuning.md, "how loud the change is").
    if (isPreset && tuningOnLoad == TuningOnLoad::unlessKept && ! tuningBefore.isUsual() && tuningFiles != tuningBefore)
        notices.add ("Tuning: " + (tuningFiles.scl.isEmpty() ? juce::String ("12 equal steps") : tuningFiles.sclName)
                     + (tuningFiles.kbm.isEmpty() ? juce::String() : ", mapped by " + tuningFiles.kbmName)
                     + " (from the preset). Lock your tuning in the TUNING menu.");

    // a preset from a newer version: what this one knows of it plays, and the player is told,
    // before saving it over the file, that the rest is not there
    if (isPreset && ! Patch::unknownParts (data).isEmpty())
        notices.add ("This sound was made with a newer version of Cnoidal: some of its settings are not used here. Saving it over its file would lose them.");

    if (! notices.isEmpty())
    {
        lastLoadNotice = notices.joinIntoString (" ");
        ++loadNotices;
    }
}

bool CnoidalProcessor::keepingUnreadable() const
{
    const juce::ScopedLock state (stateLock);
    return ! unreadableState.isEmpty() && revision() == unreadableAt;
}

juce::String CnoidalProcessor::stateNotice() const
{
    // (said only while it is still what a save hands back: once anything has been changed, the
    // save writes the sound as it is here, and the window says it is changed instead)
    const juce::ScopedLock state (stateLock);
    return keepingUnreadable() ? unreadableNotice : juce::String();
}

void CnoidalProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    {
        // A state this version could not read is handed back as it came, so that saving the
        // project here does not overwrite it, until the player changes something.
        const juce::ScopedLock state (stateLock);
        if (! unreadableState.isEmpty())
        {
            if (keepingUnreadable())
            {
                destData = unreadableState;
                return;
            }
            unreadableState.reset();
        }
    }

    const juce::String json = juce::JSON::toString (stateToVar (true), true);

    destData.reset();
    juce::MemoryOutputStream out (destData, false);
    out.write (kStateMagic, sizeof (kStateMagic));
    out.writeInt (kStateVersion);
    {
        juce::GZIPCompressorOutputStream zip (out, 6);
        zip.write (json.toRawUTF8(), json.getNumBytesAsUTF8());
    }
    out.flush();
}

void CnoidalProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return;
    if (data == nullptr || sizeInBytes <= 0)
        return;

    juce::String json;
    const auto* bytes = static_cast<const char*> (data);
    bool newer = false;

    // A state can come from anywhere (a project somebody sent, a damaged file). A few packed
    // kilobytes can unpack to gigabytes, so the unpacking stops at a limit, and the text is read
    // only if it is not nested beyond reason. A state that fails either test changes nothing.
    const bool marked = sizeInBytes > 8 && (std::memcmp (bytes, kStateMagic, sizeof (kStateMagic)) == 0
                                             || std::memcmp (bytes, kOldStateMagic, sizeof (kOldStateMagic)) == 0);

    // But one with Cnoidal's mark that this version cannot read (damaged, cut short, over one of
    // its limits) is kept as it came and handed back, as a newer version's is, and the player is
    // told. It used to be dropped without a word: the instance stayed on the sound it had, and
    // the host's next save wrote that over the project's sound for good.
    const auto refused = [&]
    {
        if (marked && (size_t) sizeInBytes <= kMaxStateBytes)
            keepUnreadable (data, sizeInBytes, Unread::damaged);
    };

    if (marked)
    {
        newer = (int) juce::ByteOrder::littleEndianInt (bytes + 4) > kStateVersion;     // (written by writeInt: little-endian)
        // A newer header is enough: what follows it may be in a form this version cannot read at
        // all, and is kept as it came without being looked into (it used to be kept only if it
        // still unpacked and parsed as this version's would).
        if (newer)
        {
            if ((size_t) sizeInBytes <= kMaxStateBytes)
                keepUnreadable (data, sizeInBytes, Unread::newer);
            return;
        }
        juce::MemoryInputStream in (bytes + 8, (size_t) sizeInBytes - 8, false);
        juce::GZIPDecompressorInputStream unzip (in);
        if (! readTextUpTo (unzip, json, kMaxStateBytes))
        {
            refused();
            return;
        }
    }
    else if ((size_t) sizeInBytes > kMaxStateBytes || ! textFromUtf8 (bytes, (size_t) sizeInBytes, json))     // a preset file, as plain text
        return;                                                     // (too long, or bytes that are not text)

    juce::var parsed;
    if (parseJson (json, parsed, kMaxStateBytes).failed())
    {
        refused();
        return;
    }

    // Cnoidal's, and from a newer version that says this one cannot read it: not read, and kept
    // to be saved back unchanged.
    newer = newer || Patch::needsNewerReader (parsed);
    if (! newer && applyState (parsed, false).isEmpty())
    {
        // Read, but with parts only a newer version knows (its new controls, choices, routes or
        // effects, in the rack as well as in the older list): what this one knows plays, and the
        // original is what is saved back, so that opening the project here and saving it does not
        // take those parts away. (Kept after the sound is in place: that change is not the
        // player's.) The other side of A/B is a whole sound too, and is looked at the same way:
        // it was rebuilt from what this version knows of it, or let go whole when it needed a
        // newer version to read it, and the next save wrote the project without it.
        juce::StringArray unknown = Patch::unknownParts (parsed);
        if (const juce::var other = parsed["session"]["compare"]["other"]; other.isObject())
            for (const auto& part : Patch::unknownParts (other))
                unknown.add ("the other side's " + part);
        bool otherRefused = false;
        {
            const juce::ScopedLock state (stateLock);
            otherRefused = otherSideRefused;
        }
        if (otherRefused || ! unknown.isEmpty())
        {
            keepUnreadable (data, sizeInBytes, otherRefused ? Unread::otherSide : Unread::newerInPart);
            return;
        }
        const juce::ScopedLock state (stateLock);
        unreadableState.reset();
        return;
    }
    if (newer)
        keepUnreadable (data, sizeInBytes, Unread::newer);
    else
        refused();                                                  // (text that is not a sound)
}

void CnoidalProcessor::keepUnreadable (const void* data, int sizeInBytes, Unread why)
{
    const juce::ScopedLock state (stateLock);
    unreadableState.replaceAll (data, (size_t) sizeInBytes);
    unreadableNotice = why == Unread::newerInPart
        ? "This project's sound was saved by a newer version of Cnoidal, and some of its settings are not used here, "
          "so it may sound different. It is saved back as it came, as long as nothing is changed here."
        : why == Unread::otherSide
        ? "The other sound of this project's A/B was saved by a newer version of Cnoidal, or is damaged, and cannot be played here: "
          "the sound playing is the one this version can read. The project is saved back as it came, as long as nothing is changed here."
        : why == Unread::newer
        ? "This project's sound was saved by a newer version of Cnoidal, which this one cannot read. "
          "It is kept as it was, and saved back unchanged, as long as nothing is changed here."
        : "This project's sound could not be read: it is damaged, or holds more than this version of Cnoidal takes. "
          "It is kept as it was, and saved back unchanged, as long as nothing is changed here.";
    unreadableAt = revision();
}

juce::String CnoidalProcessor::loadNotice() const
{
    const juce::ScopedLock state (stateLock);
    return lastLoadNotice;
}

// ---------------------------------------------------------------------------------------------
int CnoidalProcessor::currentPresetIndex() const
{
    // By where the sound came from, not by its name alone: a sound imported from elsewhere, or
    // made by ASK, is no entry of the list even where the user has a preset of that name.
    const juce::ScopedLock sl (patchLock);
    return presets.indexOfOrigin (current.name, current.category, origin);
}

juce::String CnoidalProcessor::loadPreset (int index)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    if (! juce::isPositiveAndBelow (index, presets.presets().size()))
        return "No such preset.";

    const PresetInfo info = presets.presets().getReference (index);
    juce::String error;
    const juce::var data = presets.load (info, error);
    if (error.isNotEmpty())
        return error;
    return loadPresetFrom (info, data);
}

namespace
{
    // The samples of the user's own that a sound names, read now (and so kept in the library's
    // memory for as long as these are held).
    std::vector<cno::SamplePtr> readSamplesOf (const juce::var& data)
    {
        std::vector<cno::SamplePtr> held;
        if (auto* oscs = data["osc"].getArray())
            for (const auto& o : *oscs)
            {
                juce::String why, error;
                const juce::File file = Library::sampleFile (o.getProperty ("sample", "").toString(), why);
                if (file != juce::File())
                    if (auto sample = Library::instance().sampleFromFile (file, error))
                        held.push_back (std::move (sample));
            }
        return held;
    }
}

juce::ThreadPool& CnoidalProcessor::loaderPool()
{
    if (loader == nullptr)
        loader = std::make_unique<juce::ThreadPool> (juce::ThreadPoolOptions{}.withThreadName ("Cnoidal loader").withNumberOfThreads (1));
    return *loader;
}

void CnoidalProcessor::loadPresetSoon (int index, std::function<void (const juce::String&)> then)
{
    if (! juce::isPositiveAndBelow (index, presets.presets().size()))
    {
        if (then) then ("No such preset.");
        return;
    }

    pendingPreset = index;
    const int request = ++presetRequests;
    const int epoch = stateEpoch.load();
    const PresetInfo info = presets.presets().getReference (index);
    const PresetManager* manager = &presets;
    std::weak_ptr<std::atomic<bool>> stillHere = alive;
    loaderPool().addJob ([this, info, manager, stillHere, request, epoch, then]
    {
        juce::String error;
        const juce::var data = manager->load (info, error);
        auto read = readSamplesOf (data);                       // the slow part, off the message thread
        juce::MessageManager::callAsync ([this, info, data, error, stillHere, request, epoch, then, held = std::move (read)]
        {
            const auto here = stillHere.lock();
            if (here == nullptr || ! here->load())
                return;
            // One asked for after this one is on its way: this one is not loaded on the way there
            // (stepping through the list faster than the presets load played each of them in turn).
            if (request != presetRequests)
                return;
            pendingPreset = -1;
            // A whole sound was put in place meanwhile (the host restored its state, a file was
            // dropped, an undo, ASK): it stays, and this one is not laid over it.
            if (epoch != stateEpoch.load())
            {
                patchChanged.sendChangeMessage();               // (the window stops showing this one as on its way)
                return;
            }
            const juce::String problem = error.isNotEmpty() ? error : loadPresetFrom (info, data);
            if (then) then (problem);
        });
    });
}

void CnoidalProcessor::stepPresetSoon (int direction, std::function<void (const juce::String&)> then)
{
    const int n = presets.presets().size();
    if (n == 0)
        return;
    // A step taken while the last is loading follows on from it; one taken after a preset that
    // could not be loaded goes on past that one (as long as nothing else has been loaded since),
    // instead of trying the same file again and again.
    const int now = currentPresetIndex();
    int i = pendingPreset >= 0 ? pendingPreset
          : (failedStep >= 0 && failedStep < n && failedStepFrom == now) ? failedStep
          : now;
    i = i < 0 ? (direction > 0 ? 0 : n - 1) : (i + (direction > 0 ? 1 : n - 1)) % n;
    failedStep = -1;
    loadPresetSoon (i, [this, i, then] (const juce::String& problem)
    {
        if (problem.isNotEmpty() && pendingPreset < 0)
        {
            failedStep = i;
            failedStepFrom = currentPresetIndex();
        }
        if (then) then (problem);
    });
}

juce::String CnoidalProcessor::loadPresetFrom (const PresetInfo& info, const juce::var& data)
{
    juce::String error;
    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, "Load", "load", true);
    // the name and category shown in the browser win over whatever the file says inside
    const Naming naming { info.name, info.category, false,
                          info.factory ? PresetOrigin::from (PresetOrigin::Kind::factory) : PresetOrigin::userFile (info.file) };
    error = applyState (data, true, &naming, TuningOnLoad::unlessKept);
    if (error.isEmpty())
        failedStep = -1;                                        // a preset loaded: the arrows go on from it
    return error;
}

void CnoidalProcessor::stepPreset (int direction)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return;
    const int n = presets.presets().size();
    if (n == 0)
        return;
    int i = currentPresetIndex();
    i = i < 0 ? (direction > 0 ? 0 : n - 1) : (i + (direction > 0 ? 1 : n - 1)) % n;
    loadPreset (i);
}

void CnoidalProcessor::initPatch()
{
    const Patch init;
    const cno::ParamValues defaults;
    applyState (init.toVar (defaults.v), true, nullptr, TuningOnLoad::unlessKept);
}

// =============================================================================================
// Undo and redo
// =============================================================================================
void CnoidalProcessor::beginEdit (const juce::String& name, const juce::String& key, bool isLoad)
{
    // the caller holds stateLock
    if (editDepth++ > 0)
        return;

    const bool here = onMessageThread();
    clearAfterEdit = isLoad && ! here;                  // a sound switched from another thread is not a step to go back through
    if (! here || restoring.load())
        return;

    pendingEdit = Edit();
    pendingEdit.name = name;
    pendingEdit.key = key;
    pendingEdit.isLoad = isLoad;
    {
        const juce::ScopedLock sl (patchLock);
        pendingEdit.patchBefore = current;
        pendingEdit.originBefore = origin;
    }
    pendingEdit.modifiedBefore = modified.load();
    editActive.store (true);
}

void CnoidalProcessor::endEdit()
{
    if (--editDepth > 0)
        return;

    if (! editActive.exchange (false))
    {
        if (std::exchange (clearAfterEdit, false))
            clearHistory();
        return;
    }

    Edit e = std::move (pendingEdit);
    pendingEdit = Edit();
    {
        const juce::ScopedLock sl (patchLock);
        e.patchAfter = current;
        e.originAfter = origin;
    }
    e.modifiedAfter = modified.load();

    const bool patchMoved = ! e.patchBefore.sameAs (e.patchAfter);
    if (! patchMoved && e.params.empty() && e.originBefore == e.originAfter && ! e.compare)
        return;                                         // nothing happened (the action failed, or changed nothing)

    e.hasPatch = e.isLoad || patchMoved;
    e.sticky = e.key == "info";                         // Author and Notes are saved at each pause in typing: one go at them is one step
    if (e.isLoad && e.key == "load")
        e.name = "Load " + e.patchAfter.name;
    if (! e.hasPatch)
        e.patchBefore = e.patchAfter = Patch();
    addEdit (std::move (e));
}

void CnoidalProcessor::noteParamChange (int id, float before, float after)
{
    for (auto& c : pendingEdit.params)
        if (c.id == id)
        {
            c.after = after;
            return;
        }
    pendingEdit.params.push_back ({ id, before, after });
}

void CnoidalProcessor::addEdit (Edit&& edit)
{
    // the imported wavetables held whatever the history lets go of: the sound's, and the other side's
    //
    // Read under patchLock alone, never stateLock. This is called where a gesture ends, inside
    // JUCE's lock on that parameter, and a state being restored on another thread holds stateLock
    // while it sets every parameter, which takes that same lock: waiting for stateLock here, the
    // two threads waited for each other for ever, and the host stopped. (The other side is
    // changed with patchLock held too: see setOtherSound.)
    std::set<const cno::Wavetable*> inUse;
    {
        const juce::ScopedLock sl (patchLock);
        for (const Patch* p : { static_cast<const Patch*> (&current), otherSound != nullptr ? &otherSound->patch : nullptr })
            if (p != nullptr)
                for (const auto& entry : p->userTables)
                    inUse.insert (entry.second.get());
    }
    {
        const juce::ScopedLock sl (historyLock);
        history.add (std::move (edit), inUse);
    }
    ++historyChanges;
    edited();
}

void CnoidalProcessor::clearHistory()
{
    {
        const juce::ScopedLock sl (historyLock);
        history.clear();
    }
    ++historyChanges;
}

// A gesture is one move of a control on the panel, or of a learned controller: press, turn,
// let go. Whatever it changed is one step, recorded when it ends.
void CnoidalProcessor::valueMoved (int parameterIndex, float newValue01)
{
    // Only a move made in a gesture, on the message thread, is someone editing the sound.
    // (Asked without a lock: host automation comes here on the audio thread, once for every change.)
    if (! onMessageThreadWithoutLocking() || loading.load() || restoring.load() || ! juce::isPositiveAndBelow (parameterIndex, (int) idOfIndex.size()))
        return;
    const int id = idOfIndex[(size_t) parameterIndex];
    if (id < 0 || ! gestureOpen[(size_t) id])
        return;
    // An edit from its first move, with the mouse still down: the sound is not the one it was, and
    // the revision that ASK and a kept state go by says so at once. (It moved only when the gesture
    // ended: an answer from ASK that came while a knob was held replaced the move without asking.)
    const auto at = (size_t) id;
    if (! juce::exactlyEqual (newValue01, gestureLast[at]))
    {
        gestureLast[at] = newValue01;
        gestureMoved[at] = 1;
        edited();
        if (! modified.exchange (true))
            updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    }
}

void CnoidalProcessor::gestureChanged (int parameterIndex, bool starting)
{
    if (! onMessageThread() || ! juce::isPositiveAndBelow (parameterIndex, (int) idOfIndex.size()))
        return;
    const int id = idOfIndex[(size_t) parameterIndex];
    if (id < 0)
        return;
    const auto at = (size_t) id;

    if (starting)
    {
        // A learned controller's gesture still open on this parameter (it stays open a moment after
        // the controller's last move) ends before this one begins: the host used to see two
        // gestures begun, and the end of the panel's was lost to undo.
        if (! controllerGesture && controllerIsOpen[at])
            closeControllerGesture (id);
        gestureStart[at] = value (id);
        gestureLast[at] = param (id).getValue();
        gestureWasModified[at] = modified.load() ? 1 : 0;
        gestureEpoch[at] = stateEpoch.load();
        gestureMoved[at] = 0;
        gestureOpen[at] = 1;
        return;
    }

    if (! std::exchange (gestureOpen[at], (char) 0))
        return;
    // A press that moved nothing is no edit, whatever the sound did meanwhile (a sound from ASK put
    // in place while the knob was held is not the player's change, and its value is not a move)
    if (! std::exchange (gestureMoved[at], (char) 0))
        return;

    const float before = gestureStart[at], after = value (id);
    if (juce::exactlyEqual (before, after) || restoring.load() || loading.load())
        return;
    if (gestureEpoch[at] != stateEpoch.load())
    {
        // The whole sound changed underneath (an undo made while the control was held): the move
        // is no step of its own, but what it moved stays through undo and redo of the steps
        // around it, and so does the sound's changed mark (as for a tuning chosen)
        const juce::ScopedLock sl (historyLock);
        history.markChanged();
        return;
    }

    // A move made by hand (on the panel, or with a learned controller while the song is stopped)
    // is an edit: the sound now differs from its preset. Automation is not, and has no gesture.
    if (! modified.exchange (true))
        updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));

    if (editActive.load())
    {
        noteParamChange (id, before, after);            // part of a larger change that is being collected
        return;
    }

    Edit e;
    e.name = toJuce (cno::paramInfo (id).name);
    e.key = "p" + juce::String (id);
    e.params.push_back ({ id, before, after });
    e.modifiedBefore = gestureWasModified[at] != 0;
    e.modifiedAfter = modified.load();
    e.sticky = controllerGesture;
    addEdit (std::move (e));
}

bool CnoidalProcessor::canUndo() const      { const juce::ScopedLock sl (historyLock); return history.canUndo(); }
bool CnoidalProcessor::canRedo() const      { const juce::ScopedLock sl (historyLock); return history.canRedo(); }
juce::String CnoidalProcessor::undoName() const   { const juce::ScopedLock sl (historyLock); return history.undoName(); }
juce::String CnoidalProcessor::redoName() const   { const juce::ScopedLock sl (historyLock); return history.redoName(); }

void CnoidalProcessor::endUndoGroup()
{
    const juce::ScopedLock sl (historyLock);
    history.endGroup();
}

void CnoidalProcessor::holdUndoGroup (bool mouseIsDown)
{
    const juce::ScopedLock sl (historyLock);
    history.hold (mouseIsDown);
}

bool CnoidalProcessor::undo()
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return false;
    if (! onMessageThread())
        return false;
    closeControllerGestures (true);             // a controller that has only just moved is the newest step

    // Held from taking the step to putting it back: a session restored by the host in between
    // (which empties the history) cannot be overwritten by a step from before it.
    const juce::ScopedLock state (stateLock);
    Edit e;
    {
        const juce::ScopedLock sl (historyLock);
        if (! history.takeUndo (e))
            return false;
    }
    restore (e, true);
    ++historyChanges;
    edited();
    return true;
}

bool CnoidalProcessor::redo()
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return false;
    if (! onMessageThread())
        return false;
    closeControllerGestures (true);             // (and, being a new change, leaves nothing to redo)
    const juce::ScopedLock state (stateLock);
    Edit e;
    {
        const juce::ScopedLock sl (historyLock);
        if (! history.takeRedo (e))
            return false;
    }
    restore (e, false);
    ++historyChanges;
    edited();
    return true;
}

void CnoidalProcessor::restore (const Edit& e, bool back)
{
    const juce::ScopedLock state (stateLock);
    restoring.store (true);
    ++stateEpoch;

    if (e.hasPatch)
    {
        const Patch was = patch();
        Patch p = was;
        if (e.isLoad)
            p = back ? e.patchBefore : e.patchAfter;    // the whole sound, name and all
        else
            Patch::applyDifference (back ? e.patchAfter : e.patchBefore, back ? e.patchBefore : e.patchAfter, p);

        const bool lookUp = e.isLoad || ! sameSources (was, p);
        juce::String problems[cno::kNumOscs];
        std::shared_ptr<const cno::Resources> res;
        if (lookUp)
            res = resolveResources (p, problems);

        if (e.isLoad)
        {
            previewing = nullptr;
            synth->requestPanic();
        }
        {
            const juce::ScopedLock sl (patchLock);
            current = std::move (p);
            if (lookUp)
            {
                currentResources = std::move (res);
                for (int o = 0; o < cno::kNumOscs; ++o) missing[o] = problems[o];
            }
            if (e.isLoad)
                origin = back ? e.originBefore : e.originAfter;
        }
        sendPatchToEngine();
    }

    loading.store (e.isLoad);
    for (const auto& c : e.params)
    {
        const float v = back ? c.before : c.after;
        if (e.isLoad)
            putValue (c.id, v);                         // a whole sound comes back the way a preset arrives
        else
            setValue (c.id, v);
    }
    loading.store (false);
    forgetControllerValues();

    modified.store (back ? e.modifiedBefore : e.modifiedAfter);
    if (e.compare)
    {
        setOtherSound (back ? e.otherBefore : e.otherAfter);
        compareAt.store (back ? e.slotBefore : e.slotAfter);
    }
    restoring.store (false);
    patchChanged.sendChangeMessage();
    tellHostStateChanged();
}

// =============================================================================================
// MIDI controllers
// =============================================================================================
void CnoidalProcessor::setClockForTests (std::function<juce::uint32()> newClock)
{
    const juce::ScopedLock sl (historyLock);
    clock = newClock;
    history.clock = std::move (newClock);
}

void CnoidalProcessor::learnController (int paramId)
{
    heardController.store (-1);
    learnStarted = millisecondsNow();
    learnTarget.store (juce::isPositiveAndBelow (paramId, cno::kNumParams) ? paramId : -1);
}

// Audio thread. True if the controller has been dealt with here and the engine should not see it.
bool CnoidalProcessor::controllerMoved (int controller, float value01, cno::ParamValues& target, bool mpe) noexcept
{
    if (! ControllerMap::canLearn (controller) || (mpe && controller == 74))    // 74 is the slide of an MPE controller
        return false;

    const int before = std::exchange (lastController, controller);
    if (learnTarget.load (std::memory_order_relaxed) >= 0)
    {
        // The first one heard is the one, and the message thread makes the assignment. (Each one
        // heard used to take the place of the one before: of two that moved together the later
        // was learned.) A 14-bit controller sends its fine half on the controller 32 higher right
        // after its coarse half: that one is never the one to learn, or the parameter would sweep
        // its whole range for the smallest move.
        if (controller >= 32 && controller < 64 && before == controller - 32)
            return true;
        int none = -1;
        heardController.compare_exchange_strong (none, controller, std::memory_order_relaxed);
        return true;
    }

    const int id = ControllerMap::shared().paramFor (controller);
    if (id < 0 || id >= cno::kNumParams)
        return false;

    const float real = cno::paramInfo (id).toValue (value01);
    const auto at = (size_t) id;
    auto& c = controllerValues[at];
    heldWrites[at] = c.writes.load (std::memory_order_acquire);  // (counted before the parameter is read: see processBlock)
    heldRaw[at] = raw[at]->load (std::memory_order_acquire);     // the parameter as the controller found it
    c.foundWrites.store (heldWrites[at], std::memory_order_relaxed);     // (for the other threads: see overtaken)
    c.found.store (heldRaw[at], std::memory_order_relaxed);
    target.v[id] = real;                                 // heard at once ...
    heldValue[at] = real;
    if (! isHeld[at])
    {
        isHeld[at] = 1;
        heldIds.push_back (id);
    }

    // ... and passed on to the parameter, the host and the panel
    c.norm.store (value01, std::memory_order_relaxed);
    c.posted.fetch_add (1, std::memory_order_release);
    controllersDirty.store (true, std::memory_order_release);
    return true;
}

void CnoidalProcessor::serviceControllers()
{
    if (! onMessageThread())
        return;
    const juce::uint32 now = millisecondsNow();

    // assignments made in another program (another host, the standalone application)
    if (now - lastSettingsLook > 1000)
    {
        lastSettingsLook = now;
        ControllerMap::shared().reloadIfChanged();
    }

    // learning: the first controller that moves is the one
    if (const int target = learnTarget.load(); target >= 0)
    {
        const int heard = heardController.exchange (-1);
        if (heard >= 0)
        {
            ControllerMap::shared().assign (heard, target);
            learnedCc.store (heard);
            learnedParam.store (target);
            learnTarget.store (-1);
            ++learnEvents;
        }
        else if (now - learnStarted > kLearnTimeoutMs)
            learnTarget.store (-1);
    }

    if (controllersDirty.exchange (false))
    {
        for (int id = 0; id < cno::kNumParams; ++id)
        {
            const auto at = (size_t) id;
            auto& c = controllerValues[at];
            const juce::uint32 seq = c.posted.load (std::memory_order_acquire);
            if (seq == c.taken.load (std::memory_order_relaxed))
                continue;
            if (overtaken (id, seq))
            {
                c.taken.store (seq, std::memory_order_release);      // newer than it is there already: left as it is
                continue;
            }

            auto& prm = param (id);
            const float norm = prm.convertTo0to1 (cno::paramInfo (id).toValue (c.norm.load (std::memory_order_relaxed)));

            // While the song plays, a learned controller is most likely recorded data being played
            // back: it moves the parameter and nothing else, so it adds no undo steps, does not
            // count as editing the sound, and opens no gesture for a host to record. A gesture the
            // panel already has open for this parameter is not opened a second time either.
            const bool performing = transportRunning.load (std::memory_order_relaxed);
            if (! controllerIsOpen[at] && ! gestureOpen[at] && ! performing)
            {
                // one gesture for the whole move, so a host that is recording automation writes it properly
                controllerGesture = true;
                prm.beginChangeGesture();
                controllerGesture = false;
                controllerIsOpen[at] = 1;
                controllerOpen.push_back (id);
            }
            if (! juce::exactlyEqual (norm, prm.getValue()))
            {
                // marked, so that a newer value the audio thread is holding is not let go for this one
                c.writing.store (true, std::memory_order_seq_cst);
                prm.setValueNotifyingHost (norm);
                c.wrote.store (raw[at]->load (std::memory_order_relaxed), std::memory_order_relaxed);
                c.writes.fetch_add (1, std::memory_order_release);
                c.writing.store (false, std::memory_order_release);
            }
            controllerTouched[at] = now;
            c.taken.store (seq, std::memory_order_release);
        }
    }

    closeControllerGestures (false);
}

// A value a controller sent that has not reached its parameter yet belongs to the sound that was
// there: when another is put in place it is let go (it used to be handed on over the new sound at
// the next tick, and saved with it before that).
void CnoidalProcessor::forgetControllerValues()
{
    for (int id = 0; id < cno::kNumParams; ++id)
    {
        auto& c = controllerValues[(size_t) id];
        c.taken.store (c.posted.load (std::memory_order_acquire), std::memory_order_relaxed);
    }
}

void CnoidalProcessor::closeControllerGesture (int id)
{
    const auto at = (size_t) id;
    if (! controllerIsOpen[at])
        return;
    controllerIsOpen[at] = 0;
    controllerOpen.erase (std::remove (controllerOpen.begin(), controllerOpen.end(), id), controllerOpen.end());
    controllerGesture = true;
    param (id).endChangeGesture();
    controllerGesture = false;
}

void CnoidalProcessor::closeControllerGestures (bool all)
{
    const juce::uint32 now = millisecondsNow();
    for (size_t k = 0; k < controllerOpen.size();)
    {
        const int id = controllerOpen[k];
        const auto at = (size_t) id;
        if (all || now - controllerTouched[at] >= kControllerRestMs)
        {
            controllerGesture = true;
            param (id).endChangeGesture();
            controllerGesture = false;
            controllerIsOpen[at] = 0;
            controllerOpen[k] = controllerOpen.back();
            controllerOpen.pop_back();
        }
        else
            ++k;
    }
}

// A value a controller has set that has not reached its parameter yet is still part of the sound.
float CnoidalProcessor::valueForState (int id) const noexcept
{
    const auto& c = controllerValues[(size_t) id];
    if (const juce::uint32 seq = c.posted.load (std::memory_order_acquire); seq != c.taken.load (std::memory_order_relaxed) && ! overtaken (id, seq))
        return cno::paramInfo (id).toValue (c.norm.load (std::memory_order_relaxed));
    return value (id);
}

bool CnoidalProcessor::overtaken (int id, juce::uint32 seq) const noexcept
{
    const auto& c = controllerValues[(size_t) id];
    if (c.superseded.load (std::memory_order_acquire) == seq)
        return true;                                        // the audio thread saw the newer write
    // Not seen there yet (no block has run since: a save, or the tick, straight after automation).
    // The parameter moved from where the controller found it, and not by the message thread's own
    // passing on of an earlier value (the same test as processBlock's).
    if (c.writing.load (std::memory_order_acquire))
        return false;
    const juce::uint32 writes = c.writes.load (std::memory_order_acquire);
    const float now = raw[(size_t) id]->load (std::memory_order_acquire);
    if (juce::exactlyEqual (now, c.found.load (std::memory_order_relaxed)))
        return false;
    return ! (writes != c.foundWrites.load (std::memory_order_relaxed) && juce::exactlyEqual (now, c.wrote.load (std::memory_order_relaxed)));
}

juce::String CnoidalProcessor::saveUserPreset (const juce::String& name, const juce::String& category, const juce::String& author,
                                               const juce::File* agreedToReplace)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    // Named as the Save dialog showed it (PresetManager::destination): cleaned, User for a
    // category that cleans to nothing, and spelled as the folder and file it goes into are, so
    // the sound is then found in the list as the preset it was saved as.
    const PresetManager::Destination where = PresetManager::destination (name, category);
    if (where.error.isNotEmpty())
        return where.error;
    const juce::String cleanName = where.name, finalCategory = where.category;

    // The file is written from a copy carrying the new name; the sound takes the name only once
    // the file is there, so a save that fails changes nothing.
    const juce::ScopedLock state (stateLock);
    const juce::String cleanAuthor = withSurrogatesJoined (author).trim();
    juce::var data = stateToVar (false);
    if (auto* o = data.getDynamicObject())
    {
        o->setProperty ("name", cleanName);
        o->setProperty ("category", finalCategory);
        o->setProperty ("author", cleanAuthor);
    }

    juce::String error;
    const juce::File saved = presets.save (cleanName, finalCategory, data, error, agreedToReplace);
    if (error.isEmpty())
    {
        {
            const juce::ScopedLock sl (patchLock);
            current.name = cleanName;
            current.category = finalCategory;
            current.author = cleanAuthor;
            origin = PresetOrigin::userFile (saved);
        }
        modified.store (false);
        {
            const juce::ScopedLock sl (historyLock);
            history.markSaved();
        }
        ++historyChanges;
        edited();
        patchChanged.sendChangeMessage();
        // the sound's name is the program's name: a host showing it is told it may have changed
        if (onMessageThread())
            updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
    }
    return error;
}

juce::String CnoidalProcessor::loadPresetFile (const juce::File& file)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    if (! file.existsAsFile())
        return "File not found: " + file.getFileName();

    juce::var parsed;
    if (file.getSize() > (juce::int64) kMaxPresetBytes)
        return file.getFileName() + " is too large to be a Cnoidal preset.";
    if (parseJsonFile (file, parsed, kMaxPresetBytes).failed())         // (a device or a pipe so named is read as nothing)
        return file.getFileName() + " is not a Cnoidal preset.";

    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, "Load", "load", true);
    // a file from the preset folder is that preset; any other file is a sound that has not been saved here yet
    const juce::File folder = Library::presetDir();
    const bool inFolder = file.isAChildOf (folder);
    const Naming naming { file.getFileNameWithoutExtension(),
                          file.getParentDirectory() == folder ? juce::String ("User") : file.getParentDirectory().getFileName(),
                          ! inFolder, inFolder ? PresetOrigin::userFile (file) : PresetOrigin::from (PresetOrigin::Kind::elsewhere) };
    return applyState (parsed, true, &naming, TuningOnLoad::unlessKept);
}

// =============================================================================================
// A/B compare
// =============================================================================================
std::shared_ptr<const KeptSound> CnoidalProcessor::keepCurrent() const
{
    auto kept = std::make_shared<KeptSound>();
    kept->values.resize ((size_t) cno::kNumParams);
    for (int i = 0; i < cno::kNumParams; ++i)
        kept->values[(size_t) i] = valueForState (i);
    {
        const juce::ScopedLock sl (patchLock);
        kept->patch = current;
        kept->origin = origin;
    }
    kept->modified = modified.load();
    return kept;
}

void CnoidalProcessor::setOtherSound (std::shared_ptr<const KeptSound> sound)
{
    // (swapped: the one that was there, megabytes with its wavetables, is let go of after the lock)
    const juce::ScopedLock sl (patchLock);
    otherSound.swap (sound);
}

bool CnoidalProcessor::hasOtherSound() const
{
    const juce::ScopedLock state (stateLock);
    return otherSound != nullptr;
}

juce::String CnoidalProcessor::otherSoundName() const
{
    const juce::ScopedLock state (stateLock);
    return otherSound != nullptr ? otherSound->patch.name : juce::String();
}

bool CnoidalProcessor::switchCompare()
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return false;
    if (! onMessageThread())
        return false;
    closeControllerGestures (true);             // a controller that has only just moved belongs to this side

    const juce::ScopedLock state (stateLock);
    const auto here = keepCurrent();
    const auto there = otherSound != nullptr ? otherSound : here;      // the first time, B starts as a copy of A
    const int from = compareAt.load(), to = 1 - from;
    const auto otherWas = otherSound;

    const EditScope scope (*this, "Switch to " + compareName (to), "compare" + juce::String (++compareSteps), true);
    // The other side goes in as it is held, its wavetables the very objects it had. (Written out
    // and read back, as it was, every imported table was decoded and rebuilt on each click, which
    // kept the window waiting; and the history, holding both the old tables and the new copies,
    // let go of earlier steps to stay within what it may hold.)
    applySound (there->patch, there->values.data(), {}, true, nullptr);
    {
        const juce::ScopedLock sl (patchLock);
        origin = there->origin;
    }
    modified.store (there->modified);
    setOtherSound (here);
    compareAt.store (to);
    if (editActive.load())
    {
        pendingEdit.compare = true;
        pendingEdit.slotBefore = from;
        pendingEdit.slotAfter = to;
        pendingEdit.otherBefore = otherWas;
        pendingEdit.otherAfter = here;
    }
    patchChanged.sendChangeMessage();           // (the side shown has changed even when the sound has not)
    return true;
}

void CnoidalProcessor::copyToOtherSide()
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return;
    if (! onMessageThread())
        return;
    closeControllerGestures (true);

    const juce::ScopedLock state (stateLock);
    const int slot = compareAt.load();
    Edit e;
    e.name = "Copy " + compareName (slot) + " to " + compareName (1 - slot);
    e.key = "compare" + juce::String (++compareSteps);
    e.compare = true;
    e.slotBefore = e.slotAfter = slot;
    e.otherBefore = otherSound;
    e.otherAfter = keepCurrent();
    e.modifiedBefore = e.modifiedAfter = modified.load();
    {
        const juce::ScopedLock sl (patchLock);
        e.originBefore = e.originAfter = origin;
    }
    setOtherSound (e.otherAfter);
    addEdit (std::move (e));
    patchChanged.sendChangeMessage();
    // The project holds both sides: the host is told it has changed, though nothing that plays
    // moved (only the window's own broadcaster heard of it, so a host could close without asking
    // to save the copy; undoing it was told)
    tellHostStateChanged();
}

// =============================================================================================
// Copy and paste of one module
// =============================================================================================
namespace
{
    using Module = CnoidalProcessor::Module;

    const char* moduleKindId (Module kind)
    {
        switch (kind)
        {
            case Module::Osc:    return "osc";
            case Module::Filter: return "filter";
            case Module::Env:    return "env";
            case Module::Lfo:    return "lfo";
            case Module::Seq:    return "seq";
            case Module::Fx:     return "fx";
        }
        return "";
    }

    // The module's parameters: first id and how many. An effect's are one run from its switch
    // (fxParamCount): the rack's thirteen newer effects come after the sequencers, not before the
    // oscillators, so the run is not found by looking for the next switch.
    std::pair<int, int> moduleParams (Module kind, int index)
    {
        switch (kind)
        {
            case Module::Osc:    return { cno::oscParam (index, 0), cno::OscP::Count };
            case Module::Filter: return { cno::filterParam (index, 0), cno::FltP::Count };
            case Module::Env:    return { cno::envParam (index, 0), cno::EnvP::Count };
            case Module::Lfo:    return { cno::lfoParam (index, 0), cno::LfoP::Count };
            case Module::Seq:    return { cno::seqParam (index, 0), cno::SeqP::Count };
            case Module::Fx:     return { cno::fxOnParam (index), cno::fxParamCount (index) };
        }
        return { 0, 0 };
    }

    // Clipboard text as a copied sound, or void if it is not one. A right-click on any module
    // reads whatever is on the clipboard, copied from anywhere, so it is read as warily as a
    // preset from somewhere else: no longer than one may be, and through parseJson, because
    // JUCE's own reader overflows the stack on text nested a hundred thousand deep. (The length
    // first, before even the quick look: the clipboard can hold anything, of any length.)
    juce::var clipData (const juce::String& text)
    {
        if (text.getNumBytesAsUTF8() > kMaxPresetBytes || ! text.trimStart().startsWith ("{") || ! text.contains ("\"module\""))
            return {};
        juce::var data;
        if (parseJson (text, data, kMaxPresetBytes).failed() || ! (data.hasProperty ("cnoidal") || data.hasProperty ("soliton")))
            return {};
        return data;
    }

    // Which module a copied sound says it holds: false if none that Cnoidal has.
    bool moduleInClip (const juce::var& data, Module& kind, int& index)
    {
        const juce::var module = data["module"];
        if (! module.isObject())
            return false;

        const juce::String id = module["kind"].toString();
        for (const Module k : { Module::Osc, Module::Filter, Module::Env, Module::Lfo, Module::Seq, Module::Fx })
        {
            if (id != moduleKindId (k))
                continue;
            const juce::var at = module["index"];
            if (! at.isInt() && ! at.isInt64() && ! at.isDouble())
                return false;
            const double i = (double) at;
            if (! (i >= 0.0 && i < (double) CnoidalProcessor::moduleCount (k)) || ! juce::exactlyEqual (i, std::floor (i)))
                return false;
            kind = k;
            index = (int) i;
            return true;
        }
        return false;
    }

    // The same table as a preset saves it (16-bit samples): one that has been through the
    // clipboard is still the table it was copied from.
    bool sameTable (const cno::Wavetable& a, const cno::Wavetable& b)
    {
        const auto& x = a.sourceData();
        const auto& y = b.sourceData();
        if (a.numFrames() != b.numFrames() || x.size() != y.size())
            return false;
        const auto saved = [] (float v) { return juce::jlimit (-32767, 32767, juce::roundToInt (v * 32767.0f)); };
        for (size_t i = 0; i < x.size(); ++i)
            if (saved (x[i]) != saved (y[i]))
                return false;
        return true;
    }
}

int CnoidalProcessor::moduleCount (Module kind) noexcept
{
    switch (kind)
    {
        case Module::Osc:    return cno::kNumOscs;
        case Module::Filter: return cno::kNumFilters;
        case Module::Env:    return cno::kNumEnvs;
        case Module::Lfo:    return cno::kNumLfos;
        case Module::Seq:    return cno::kNumSeqs;
        case Module::Fx:     return cno::Fx::Count;
    }
    return 0;
}

juce::String CnoidalProcessor::moduleName (Module kind, int index)
{
    const juce::String n (index + 1);
    switch (kind)
    {
        case Module::Osc:    return oscName (index);
        case Module::Filter: return "Filter " + n;
        case Module::Env:    return "Env " + n;
        case Module::Lfo:    return "LFO " + n;
        case Module::Seq:    return "Seq " + n;
        case Module::Fx:     return index == cno::Fx::Filter ? juce::String ("FX Filter") : juce::String (cno::fxName (index));
    }
    return {};
}

// The whole sound in the preset format, with a note of which module is meant: read back through
// the same code as a preset, a clip is checked as carefully as one. Its routes are left out, and
// any imported wavetable but the one the copied oscillator plays.
juce::String CnoidalProcessor::copyModule (Module kind, int index) const
{
    if (! juce::isPositiveAndBelow (index, moduleCount (kind)))
        return {};

    juce::var data = stateToVar (false);
    auto* root = data.getDynamicObject();
    root->removeProperty ("mod");
    if (auto* tables = data["tables"].getDynamicObject())
    {
        // Only an oscillator plays a table. (Looked up for any other module, `index` ran past the
        // three oscillators, and JUCE checks a var's index only in a debug build: a copy of Env 4,
        // LFO 4 or an effect from Chorus on took the host down.)
        juce::String table;
        if (const auto* oscs = data["osc"].getArray(); kind == Module::Osc && oscs != nullptr && juce::isPositiveAndBelow (index, oscs->size()))
            table = oscs->getReference (index)["table"].toString();
        juce::Array<juce::Identifier> others;
        for (const auto& t : tables->getProperties())
            if (kind != Module::Osc || "user:" + t.name.toString() != table)
                others.add (t.name);
        for (const auto& t : others)
            tables->removeProperty (t);
    }

    auto* module = new juce::DynamicObject();
    module->setProperty ("kind", moduleKindId (kind));
    module->setProperty ("index", index);
    module->setProperty ("name", moduleName (kind, index));
    root->setProperty ("module", juce::var (module));
    return juce::JSON::toString (data, true);
}

bool CnoidalProcessor::readModuleClip (const juce::String& text, Module& kind, int& index)
{
    return moduleInClip (clipData (text), kind, index);
}

juce::String CnoidalProcessor::pasteModule (Module kind, int index, const juce::String& text)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    if (! onMessageThread())
        return "A module can only be pasted from the panel.";
    if (! juce::isPositiveAndBelow (index, moduleCount (kind)))
        return "There is no such module.";

    const juce::var data = clipData (text);
    Module fromKind;
    int from = 0;
    if (! moduleInClip (data, fromKind, from))
        return "There is no copied module to paste.";
    if (fromKind != kind || (kind == Module::Fx && from != index))
        return moduleName (fromKind, from) + " cannot go into " + moduleName (kind, index) + ".";

    Patch source;
    std::vector<float> values ((size_t) cno::kNumParams);
    juce::String error;
    if (! Patch::fromVar (data, source, values.data(), error))
        return error;

    closeControllerGestures (true);
    const juce::ScopedLock state (stateLock);
    const EditScope scope (*this, "Paste into " + moduleName (kind, index), "paste" + juce::String (++pastes));
    const Patch before = patch();
    const auto [first, count] = moduleParams (kind, index);
    const int sourceFirst = moduleParams (kind, from).first;
    bool changed = false;

    // what is not a parameter first, so a change of type finds its wavetable or sample in place
    if (kind == Module::Osc)
    {
        Patch p = patch();
        p.osc[index] = source.osc[from];
        if (const juce::String ref = source.osc[from].table; ref.startsWith ("user:"))
        {
            const auto it = source.userTables.find (ref.substring (5));
            if (it == source.userTables.end() || it->second == nullptr)
            {
                p.osc[index].table = Patch().osc[index].table;     // (the clip lacked it: the usual table)
            }
            else
            {
                // a table of the same name that is not the same table is not replaced (other
                // oscillators may play it): this one comes in under a name of its own
                const juce::String given = ref.substring (5);
                juce::String name = given;
                cno::WavetablePtr table = it->second;
                for (int n = 2; p.userTables.count (name) > 0 && p.userTables.at (name) != nullptr
                                && ! sameTable (*p.userTables.at (name), *table); ++n)
                    name = given.substring (0, 44).trimEnd() + " " + juce::String (n);
                if (p.userTables.count (name) == 0)
                    p.userTables[name] = name == given ? std::move (table)
                                                       : cno::Wavetable::fromFrames (name.toStdString(), table->sourceData().data(),
                                                                                     table->numFrames(), cno::Wavetable::Normalize::None);
                p.osc[index].table = "user:" + name;
            }
        }
        pruneUserTables (p);
        juce::String problems[cno::kNumOscs];
        auto res = resolveResources (p, problems);
        {
            const juce::ScopedLock sl (patchLock);
            current.osc[index] = p.osc[index];
            current.userTables = p.userTables;
            currentResources = res;
            for (int o = 0; o < cno::kNumOscs; ++o) missing[o] = problems[o];
        }
        synth->setResources (withPreview (std::move (res)));
    }
    else if (kind == Module::Lfo || kind == Module::Seq)
    {
        cno::LfoShapes shapes;
        {
            const juce::ScopedLock sl (patchLock);
            if (kind == Module::Lfo)
                current.lfos.shape[index] = source.lfos.shape[from];
            else
                current.lfos.seq[index] = source.lfos.seq[from];
            shapes = current.lfos;
        }
        synth->setLfoShapes (shapes);
    }

    for (int i = 0; i < count; ++i)
    {
        const float was = value (first + i);
        setValue (first + i, values[(size_t) (sourceFirst + i)]);
        changed = changed || ! juce::exactlyEqual (was, value (first + i));
    }

    if (changed || ! before.sameAs (patch()))
        markModified();
    return {};
}

// =============================================================================================
// Tuning
// =============================================================================================
juce::String CnoidalProcessor::useTuning (const TuningFiles& files)
{
    cno::Scale scale;
    cno::KeyMap map = cno::KeyMap::standard();
    std::string error;
    if (files.scl.isEmpty())
    {
        for (int i = 1; i <= 12; ++i)
            scale.cents.push_back (100.0 * i);
    }
    else if (! cno::parseScale (files.scl.toStdString(), scale, error))
        return toJuce (error);
    if (files.kbm.isNotEmpty() && ! cno::parseKeyMap (files.kbm.toStdString(), map, error))
        return toJuce (error);

    cno::Tuning tuning;
    if (! cno::makeTuning (scale, map, tuning, error))
        return toJuce (error);

    const juce::ScopedLock state (stateLock);
    tuningFiles = files;
    synth->setTuning (tuning);
    return {};
}

juce::String CnoidalProcessor::loadTuningFile (const juce::File& file)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    // Only a plain file, and never more than its size limit: a pipe named .scl would hold the
    // message thread until something wrote to it, and a link to /dev/zero would read without end.
    juce::String text;
    if (const juce::Result read = readTextFile (file, text, 1024 * 1024); read.failed())
        return file.getFileName() + " cannot be read as a Scala file: " + read.getErrorMessage().trimCharactersAtEnd (".").toLowerCase() + ".";
    if (text.trim().isEmpty())
        return file.getFileName() + " is empty.";
    const juce::String name = file.getFileNameWithoutExtension();
    if (file.hasFileExtension ("kbm"))
        return setKeyMap (text, name);
    if (file.hasFileExtension ("scl"))
        return setScale (text, name);
    return file.getFileName() + " is neither a Scala scale (.scl) nor a keyboard mapping (.kbm).";
}

juce::String CnoidalProcessor::setSoundTuning (const TuningFiles& files)
{
    const juce::ScopedLock state (stateLock);
    if (const juce::String error = useTuning (files); error.isNotEmpty())
        return error;
    {
        const juce::ScopedLock sl (patchLock);
        current.tuning = files;
    }
    markModified();                                     // (saved with the sound now; not a step of undo)
    {
        // ... and so it stays through undo and redo, and the sound stays marked changed
        const juce::ScopedLock sl (historyLock);
        history.markChanged();
    }
    return {};
}

void CnoidalProcessor::syncTuning()
{
    const juce::ScopedLock state (stateLock);
    TuningFiles wanted;
    {
        const juce::ScopedLock sl (patchLock);
        wanted = current.tuning;
    }
    if (wanted == tuningFiles)
        return;
    if (useTuning (wanted).isNotEmpty())
    {
        // one that cannot be used now is let go, and the keys play as usual
        {
            const juce::ScopedLock sl (patchLock);
            current.tuning = {};
        }
        useTuning ({});
    }
}

bool CnoidalProcessor::keepsTuning()                { return settings::keepTuning(); }
void CnoidalProcessor::setKeepsTuning (bool keep)   { settings::setKeepTuning (keep); }

juce::String CnoidalProcessor::setScale (const juce::String& scl, const juce::String& name)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    TuningFiles files;
    {
        const juce::ScopedLock state (stateLock);
        files = tuningFiles;
    }
    files.scl = scl;
    const juce::String clean = withSurrogatesJoined (name).trim();
    files.sclName = clean.isNotEmpty() ? clean.substring (0, SoundTuning::kMaxNameLength) : juce::String ("Scale");
    return setSoundTuning (files);
}

juce::String CnoidalProcessor::setKeyMap (const juce::String& kbm, const juce::String& name)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    TuningFiles files;
    {
        const juce::ScopedLock state (stateLock);
        files = tuningFiles;
    }
    files.kbm = kbm;
    const juce::String clean = withSurrogatesJoined (name).trim();
    files.kbmName = clean.isNotEmpty() ? clean.substring (0, SoundTuning::kMaxNameLength) : juce::String ("Mapping");
    return setSoundTuning (files);
}

void CnoidalProcessor::resetScale()
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return;
    TuningFiles files;
    {
        const juce::ScopedLock state (stateLock);
        files = tuningFiles;
    }
    files.scl = files.sclName = {};
    if (setSoundTuning (files).isNotEmpty())
        setSoundTuning ({});                // (a mapping that needed that scale goes with it)
}

void CnoidalProcessor::resetKeyMap()
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return;
    TuningFiles files;
    {
        const juce::ScopedLock state (stateLock);
        files = tuningFiles;
    }
    files.kbm = files.kbmName = {};
    setSoundTuning (files);
}

juce::String CnoidalProcessor::scaleName() const
{
    const juce::ScopedLock state (stateLock);
    return tuningFiles.scl.isEmpty() ? juce::String() : tuningFiles.sclName;
}

juce::String CnoidalProcessor::keyMapName() const
{
    const juce::ScopedLock state (stateLock);
    return tuningFiles.kbm.isEmpty() ? juce::String() : tuningFiles.kbmName;
}

juce::String CnoidalProcessor::loadSound (const juce::var& data, const juce::String& stepName, bool sameStep)
{
    const LongCalls::Scope call (longCalls);
    if (! call)
        return "Cnoidal is closing.";
    const juce::ScopedLock state (stateLock);

    // A key of its own: unlike presets clicked through in the browser, two of these in a row are
    // two steps, and undo takes back one at a time. `sameStep` keeps the last one's key, so that
    // this sound joins its step (ASK's finished sound after the starting sound it began from).
    if (! sameStep || soundsLoaded == 0)
        ++soundsLoaded;
    const EditScope scope (*this, stepName, "sound" + juce::String (soundsLoaded), true);
    const juce::String error = applyState (data, true, nullptr, TuningOnLoad::current);     // (ASK writes no tuning)
    if (error.isEmpty())
    {
        {
            const juce::ScopedLock sl (patchLock);
            origin = PresetOrigin::from (PresetOrigin::Kind::elsewhere);      // (in no list, whatever its name)
        }
        modified.store (true);                          // it exists nowhere but here until it is saved
    }
    return error;
}

#if CNOIDAL_ASSIST
assist::Session& CnoidalProcessor::assistSession()
{
    if (assist == nullptr)
    {
        assist = std::make_unique<assist::Session> (presets);
        assist->onSound = [this] (const assist::Sound& sound, const juce::String& stepName, bool sameStep)
        {
            loadSound (sound.toVar(), stepName, sameStep);
        };
        // different after any edit by hand (from the first move of a control, while the mouse is
        // still down), undo or redo, a tuning chosen, and after any whole sound put in place (a
        // preset, a project's state): what tells a finished request that the sound it was sent
        // from is not the one in the synth any more
        assist->soundRevision = [this] { return revision(); };
    }
    return *assist;
}
#endif

} // namespace cnoidal

// =============================================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new cnoidal::CnoidalProcessor();
}
