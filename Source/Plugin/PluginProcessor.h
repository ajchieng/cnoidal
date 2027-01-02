// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the plug-in processor: connects the host (parameters, MIDI, transport, saved state)
// to the engine, and owns the patch and the preset list.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <condition_variable>
#include <mutex>

#include "Engine/Engine.h"
#include "History.h"
#include "Patch.h"
#include "PresetManager.h"
#include "TableDraft.h"

// Text to sound (the ASK page) is built in unless the build says otherwise.
#ifndef CNOIDAL_ASSIST
 #define CNOIDAL_ASSIST 0
#endif

namespace cnoidal
{

#if CNOIDAL_ASSIST
namespace assist { class Session; }
#endif

inline juce::String toJuce (const std::string& s)   { return juce::String::fromUTF8 (s.data(), (int) s.size()); }

// The message thread, kept waiting in a message of this object's until it is released or this
// goes. Unlike a MessageManagerLock, the wait for it to come has a limit: a host whose message
// thread is not handling messages (it is waiting for the very thread that lets go of the
// plug-in, or there is no message loop at all) does not hang.
class MessageThreadHold
{
public:
    MessageThreadHold() = default;
    ~MessageThreadHold()                        { release(); }

    bool holdWithin (int milliseconds);         // false if the message thread did not come in time
    void release();

private:
    struct Shared;
    std::shared_ptr<Shared> held;
    JUCE_DECLARE_NON_COPYABLE (MessageThreadHold)
};

// The calls that can take seconds: they read, decode or copy files (a long sample dropped on the
// window, a preset whose samples are read, undo putting one back). A host that lets go of the
// plug-in on a thread of its own while one of them runs waits for it to end; once the plug-in is
// being let go of, none starts. (The message thread is otherwise waited for two seconds at most,
// and a long sample takes longer than that to read: what the call still used was taken away.)
class LongCalls
{
public:
    bool enter();                   // false once closed: the call is not made
    void leave();
    void close();                   // no call starts from now on
    void waitForRunning();          // until the calls under way have ended

    struct Scope                    // one call, for as long as it lasts
    {
        explicit Scope (LongCalls& c) : calls (c), entered (c.enter()) {}
        ~Scope()                    { if (entered) calls.leave(); }
        explicit operator bool() const noexcept { return entered; }
        LongCalls& calls;
        const bool entered;
        JUCE_DECLARE_NON_COPYABLE (Scope)
    };

private:
    std::mutex lock;
    std::condition_variable ended;
    int running = 0;
    bool closed = false;
};

class CnoidalProcessor : public juce::AudioProcessor
{
    // Declared first, so it goes last: held while everything else is taken down (see the destructor).
    MessageThreadHold teardownHold;
    LongCalls longCalls;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);  // for work that ends after this has gone

public:
    CnoidalProcessor();
    ~CnoidalProcessor() override;

    // ---- juce::AudioProcessor ----
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                         { return true; }

    const juce::String getName() const override             { return CNOIDAL_PRODUCT_NAME; }
    bool acceptsMidi() const override                       { return true; }
    bool producesMidi() const override                      { return false; }
    bool isMidiEffect() const override                      { return false; }
    bool supportsMPE() const override                       { return true; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override                           { return 1; }
    int getCurrentProgram() override                        { return 0; }
    void setCurrentProgram (int) override                   {}
    const juce::String getProgramName (int) override        { return currentPatchName(); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- parameters ----
    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter& param (int id) noexcept     { return *params[(size_t) id]; }
    float value (int id) const noexcept                     { return raw[(size_t) id]->load (std::memory_order_relaxed); }
    void setValue (int id, float realValue);                 // one complete host gesture; message thread

    // ---- patch ----
    // Reading is safe from any thread except the audio thread; changes come from the message thread.
    Patch patch() const;
    juce::String currentPatchName() const;
    bool isModified() const noexcept                         { return modified.load (std::memory_order_relaxed); }

    void setModMatrix (const cno::ModMatrix& m);
    void setLfoShape (int lfo, const cno::LfoShape& shape);
    void setSeqPattern (int seq, const cno::SeqPattern& pattern);
    // A new rack, as one undo step named `editName`. An effect that leaves the rack is switched off
    // and one that comes into it switched on; a rack that only moves effects changes no switch.
    void setFxRack (const cno::FxRack& rack, const juce::String& editName = "Effect Rack");
    void setMacroName (int macro, const juce::String& name);
    void setPatchInfo (const juce::String& author, const juce::String& notes);

    // reference: "factory:<name>", "user:<name>" (tables) or "sample:<path in the samples folder>".
    // importSample keeps a copy of a file from anywhere else in the samples folder.
    // All return an error message, or an empty string on success.
    juce::String setOscTable (int osc, const juce::String& reference);
    juce::String setOscSample (int osc, const juce::String& reference, bool adoptRootAndLoop);
    juce::String importWavetable (int osc, const juce::File& file);     // (at once, for the tools: the window uses importWavetableSoon)
    juce::String importSample (int osc, const juce::File& file);
    // A wavetable file from the window (Import wavetable..., a file dropped on the oscillator, one
    // picked under Source > User): checked, read and kept in the Wavetables folder on a thread of
    // its own (Library::importTableFile), so a large or odd file cannot stop the window, and the
    // oscillator gets the table afterwards. Only if the sound is still the one it was asked for:
    // after another sound has been put in place (a preset, New sound, A/B, undo, the host) or
    // another table chosen for that oscillator, or when another import into it has been asked for
    // since, the table is not put in (the copy is kept). `then` gets the error message, or empty,
    // on the message thread. Message thread.
    void importWavetableSoon (int osc, const juce::File& file, std::function<void (const juce::String&)> then = {});

    // For the wavetable editor. applyUserTable keeps the table inside the patch under that name
    // and gives it to the oscillator. previewTable only lets the oscillator play a table while
    // it is being drawn: nothing in the patch changes, and an empty pointer ends it.
    juce::String applyUserTable (int osc, const juce::String& name, cno::WavetablePtr table);
    void previewTable (int osc, cno::WavetablePtr table);
    cno::WavetablePtr previewedTable (int osc) const;        // what that oscillator is being given to play instead, if anything
    // The wavetable editor's unapplied drawing, while its window is closed: the next window opens
    // the editor on it again (see TableEditorState). Message thread only.
    void keepTableEditor (std::unique_ptr<TableEditorState> state)   { keptTableEditor = std::move (state); }
    std::unique_ptr<TableEditorState> takeKeptTableEditor()         { return std::move (keptTableEditor); }
    bool hasKeptTableEditor() const noexcept                        { return keptTableEditor != nullptr; }

    std::shared_ptr<const cno::Resources> resources() const;
    juce::String missingSample (int osc) const;              // non-empty if the patch's sample file was not found

    // ---- presets ----
    PresetManager presets;
    int  currentPresetIndex() const;                         // -1 if the patch is not in the preset list
    juce::String loadPreset (int index);                     // returns an error message, or empty
    void stepPreset (int direction);

    // The same for the window: the sample files a preset names are read on a thread of their own
    // first, so the window does not stop while they load, and the sound changes once they have.
    // `then` gets the error message, or empty, on the message thread. Message thread.
    void loadPresetSoon (int index, std::function<void (const juce::String&)> then = {});
    // The next or previous preset, from the one loaded (or the one still loading). One that cannot
    // be loaded is told to `then`, and the next step goes on past it.
    void stepPresetSoon (int direction, std::function<void (const juce::String&)> then = {});
    int presetBeingLoaded() const noexcept          { return pendingPreset; }      // -1 if none
    void initPatch();
    // Saves the sound as a user preset, where PresetManager::destination says. `agreedToReplace`
    // is for the Save dialog: the preset it said SAVE would replace (an invalid File: none), and
    // any other found there as the file is written is left alone (PresetManager::save). Without
    // it, one there is replaced.
    juce::String saveUserPreset (const juce::String& name, const juce::String& category, const juce::String& author,
                                 const juce::File* agreedToReplace = nullptr);
    juce::String loadPresetFile (const juce::File& file);

    // Puts a whole new sound in place as one step of its own for undo, called `stepName`. The
    // sound counts as not saved yet. Returns an error message, or empty. Message thread.
    juce::String loadSound (const juce::var& data, const juce::String& stepName, bool sameStep = false);

   #if CNOIDAL_ASSIST
    // ---- text to sound ----
    // The conversation behind the ASK page. It is made the first time it is asked for, so an
    // instance that never opens the page pays nothing. Message thread.
    assist::Session& assistSession();
   #endif

    static constexpr int kNumPages = CNOIDAL_ASSIST ? 4 : 3;       // VOICE, EFFECTS, ROUTING and, with text to sound, ASK

    // Fires (asynchronously, on the message thread) whenever the patch changes.
    juce::ChangeBroadcaster patchChanged;

    // ---- undo and redo (message thread) ----
    // Covers what is done on the plug-in's own panel or from a learned controller: parameters,
    // modulation, LFO shapes, effect order, names, wavetables, samples and loading presets.
    // Automation played by the host is not part of it. A session being restored empties it.
    bool canUndo() const;
    bool canRedo() const;
    juce::String undoName() const;                           // what the next undo takes back; empty if nothing
    juce::String redoName() const;
    bool undo();
    bool redo();
    void endUndoGroup();                                     // the next change starts a new step
    void holdUndoGroup (bool mouseIsDown);                   // one press of the mouse is one step
    int  historyVersion() const noexcept                     { return historyChanges.load (std::memory_order_relaxed); }

    // ---- A/B compare (message thread) ----
    // Two sounds side by side: the one playing, A or B, and the other, kept whole. Switching puts
    // the other in place and keeps this one, as one step of undo (undoing it switches back). The
    // first switch to B starts it as a copy of A. Both are saved with the project; a preset loads
    // into the side that is playing.
    int  compareSlot() const noexcept                        { return compareAt.load (std::memory_order_relaxed); }    // 0: A, 1: B
    bool hasOtherSound() const;                              // false until the first switch
    juce::String otherSoundName() const;                     // the name of the sound on the other side
    bool switchCompare();                                    // false if the other sound could not be put in place
    void copyToOtherSide();                                  // the other side becomes a copy of this sound (one step of undo)
    static juce::String compareName (int slot)               { return slot == 0 ? "A" : "B"; }

    // ---- copy and paste of one module (message thread) ----
    // An oscillator (with its wavetable or sample), a filter, an envelope, an LFO (with its
    // shape), a step sequencer (with its pattern) or an effect, as text for the clipboard; and
    // such text put into a module of the same kind, here or in another instance, as one step of
    // undo. An effect goes only into the same effect. Routes stay where they are: what modulates
    // a module, and what it modulates, belongs to the sound around it.
    enum class Module { Osc, Filter, Env, Lfo, Seq, Fx };
    static int moduleCount (Module) noexcept;
    static juce::String moduleName (Module, int index);     // "Osc B", "Filter 1", "Env 2", "LFO 3", "Seq 1", "Reverb"
    juce::String copyModule (Module, int index) const;      // empty if there is no such module
    // What clipboard text holds: false if it is not a module copied from Cnoidal.
    static bool readModuleClip (const juce::String& text, Module& kind, int& index);
    juce::String pasteModule (Module, int index, const juce::String& text);     // an error, or empty

    // ---- MIDI learn ----
    // The assignments themselves are in ControllerMap (shared by every instance).
    void learnController (int paramId);                      // the next controller that moves gets it; -1 cancels
    int  learningParam() const noexcept                      { return learnTarget.load (std::memory_order_relaxed); }
    int  learnCount() const noexcept                         { return learnEvents.load (std::memory_order_relaxed); }   // goes up with every assignment made here
    int  lastLearnedController() const noexcept              { return learnedCc.load (std::memory_order_relaxed); }
    int  lastLearnedParam() const noexcept                   { return learnedParam.load (std::memory_order_relaxed); }

    // Hands what the controllers did on the audio thread on to the parameters (and so to the
    // host and the panel). A timer calls this thirty times a second; the tests call it directly.
    void serviceControllers();

    // Puts each effect that is switched on but not in the rack into it, where the usual order
    // puts it, if there is room: in a full rack it takes the place of an effect that is off.
    // Host automation, a learned controller or the host's own list of parameters can switch on
    // an effect the rack does not hold, which would otherwise make no sound (a project from 1.2,
    // where every effect was always there, would lose the effects it switches on), and the
    // rack it is put in is saved with the project. Not a step for undo, nor an edit of the
    // sound: the switch was the change. Message thread; the same timer calls this, and the
    // tests call it directly.
    void putSwitchedOnEffectsInRack();

    // Milliseconds for what is decided by time on the message thread: which edits are one step for
    // undo, when a controller has come to rest, when learning gives up. A test gives a clock it
    // steps forward itself, instead of waiting; an empty one is the system's clock.
    void setClockForTests (std::function<juce::uint32()> clock);
    std::function<void()> whileImportingForTests;            // (called in importSample, between reading the file and using it)

    // ---- for the editor and the tools ----
    cno::Engine& engine() noexcept                           { return *synth; }
    // The on-screen keyboard. Its notes reach the audio thread through a queue that takes no lock,
    // and the notes the host plays reach its display the other way, on the message thread.
    juce::MidiKeyboardState keyboardState;
    // The on-screen keyboard's clicks are on one channel of it, and the notes the host plays are
    // shown on another: a note the host let go used to take a held click's key with it, so letting
    // go of the mouse found nothing to release and the clicked note hung.
    static constexpr int kClickChannel = 1, kEchoChannel = 2;
    static constexpr juce::uint32 kStaleClickMs = 200;      // a click that waited longer (the host was not playing) is not played
    void releaseClickedKeys()                       { keyboardState.allNotesOff (kClickChannel); }    // message thread
    void panic()                                             { synth->requestPanic(); }
    std::atomic<float> uiScale { 1.0f };
    std::atomic<int>   uiTab { 0 };
    std::atomic<int>   uiOpenOsc { -1 };       // the oscillator row opened to show all its controls, -1 for none
    // How many octaves the on-screen keyboard is moved from C1 to C5. Saved with the project.
    static constexpr int kKeyboardOctaveLimit = 3;  // -3 starts at note 0, +3 ends at note 120
    std::atomic<int>   uiKeyboardOctave { 0 };
    std::atomic<float> cpuLoad { 0.0f };

    // The tempo the synced LFOs, sequencers, arpeggiator and delay follow while the host gives
    // none. The standalone app has no song, so this is its tempo. Saved with the project.
    static constexpr float kMinTempo = 20.0f, kMaxTempo = 300.0f, kDefaultTempo = 120.0f;
    std::atomic<float> ownTempo { kDefaultTempo };
    void setOwnTempo (float bpm) noexcept;                   // kept within the range, to a tenth of a beat
    // The window shows TEMPO in the standalone app, where nothing else sets it (and for the tools).
    bool showsOwnTempo() const noexcept                      { return wrapperType == wrapperType_Standalone || ownTempoShown; }
    bool ownTempoShown = false;

    // ---- tuning (message thread) ----
    // A Scala scale (.scl) and keyboard mapping (.kbm): the pitch of every key. It is part of the
    // sound (Patch::tuning): a preset may carry one, A and B each keep their own, a saved preset
    // and the project keep it. Loading a preset puts its tuning in place, or twelve equal steps
    // for a preset with none, unless keepsTuning(); a sound from ASK keeps the tuning that is set.
    // Without a mapping, middle C plays the scale's first note at its usual pitch. Choosing one
    // here marks the sound changed and is not a step of undo; loading a preset is one step with
    // its tuning.
    juce::String loadTuningFile (const juce::File&);         // a .scl or a .kbm; an error, or empty
    juce::String setScale (const juce::String& scl, const juce::String& name);       // an error, or empty
    juce::String setKeyMap (const juce::String& kbm, const juce::String& name);
    void resetScale();                                       // twelve equal steps
    void resetKeyMap();                                      // the usual mapping
    juce::String scaleName() const;                          // empty for twelve equal steps
    juce::String keyMapName() const;                         // empty for the usual mapping

    // "Keep my tuning": while on, loading a preset (or Init) leaves the tuning as it is. The
    // person's setting, kept with the window size and author (Plugin/Settings.h), not the project's.
    static bool keepsTuning();
    static void setKeepsTuning (bool keep);

    // Not empty when the host handed over a state this version cannot read, or can read only in
    // part (one saved by a newer Cnoidal, or one that is damaged or over this version's limits):
    // what to tell the player. That state is saved back unchanged until something is edited.
    juce::String stateNotice() const;

    // A preset or sound loaded with parts this version does not know (one from a newer Cnoidal), or
    // a preset that changed the tuning the player had set: the count goes up with each, and the
    // window says what loadNotice() holds.
    int  loadNoticeCount() const noexcept                    { return loadNotices.load (std::memory_order_relaxed); }
    juce::String loadNotice() const;

    // The whole sound as JSON (the preset format); with the session extras when asked.
    juce::var stateToVar (bool forSession) const;
    // naming: the name, category and kind a preset is loaded as, put in place before the host is
    // told (it read the name inside the file otherwise, where the file had been renamed)
    struct Naming { juce::String name, category; bool keepCategory = false; PresetOrigin origin; };
    // Which tuning a sound loaded as a preset plays in: its own (twelve equal steps if it has none),
    // its own unless the player keeps theirs (keepsTuning), or the one already set.
    enum class TuningOnLoad { sound, unlessKept, current };
    juce::String applyState (const juce::var& data, bool isPreset, const Naming* naming = nullptr,
                             TuningOnLoad tuningOnLoad = TuningOnLoad::sound);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::shared_ptr<const cno::Resources> withPreview (std::shared_ptr<const cno::Resources> res) const;
    // applyState for a sound already read: data is what it was read from (for the session, and
    // for what a newer version wrote), or nothing for a sound held whole, as A/B holds the other side
    void applySound (Patch p, const float* values, const juce::var& data, bool isPreset, const Naming* naming,
                     TuningOnLoad tuningOnLoad = TuningOnLoad::sound);
    void sendPatchToEngine();
    void markModified();
    void tellHostStateChanged();
    void tellAudioUnitHost();                       // (from the controller timer)

    // undo
    struct EditScope;
    void beginEdit (const juce::String& name, const juce::String& key, bool isLoad);
    void endEdit();
    void addEdit (Edit&& edit);
    void noteParamChange (int id, float before, float after);
    void clearHistory();
    void restore (const Edit& edit, bool back);
    void gestureChanged (int parameterIndex, bool starting);
    void valueMoved (int parameterIndex, float newValue01);

    // controllers
    bool controllerMoved (int controller, float value01, cno::ParamValues& target, bool mpe) noexcept;
    void closeControllerGestures (bool all);
    void closeControllerGesture (int id);
    void forgetControllerValues();                  // message thread
    void putValue (int id, float realValue);        // without a gesture
    void keepExactly (int id, float realValue);
    float valueForState (int id) const noexcept;

    std::unique_ptr<cno::Engine> synth;
    std::unique_ptr<TableEditorState> keptTableEditor;      // (message thread)
    std::vector<juce::RangedAudioParameter*> params;
    std::vector<std::atomic<float>*> raw;

    mutable juce::CriticalSection stateLock;        // held for the whole of any change to the patch, and to read it whole
    mutable juce::CriticalSection patchLock;        // held briefly, to read or swap the members below
    Patch current;
    PresetOrigin origin;                            // where the patch came from: the factory bank, the user's folder (which file), elsewhere
    std::shared_ptr<const cno::Resources> currentResources;
    juce::String missing[cno::kNumOscs];
    std::atomic<bool> modified { false };
    std::atomic<bool> loading { false };

    int previewOsc = 0;                             // the wavetable being drawn in the editor, if any (stateLock)
    cno::WavetablePtr previewing;
    int soundsLoaded = 0;                           // by loadSound (stateLock)

   #if CNOIDAL_ASSIST
    std::unique_ptr<assist::Session> assist;
   #endif

    struct ParamWatcher;
    std::unique_ptr<ParamWatcher> watcher;
    std::vector<int> idOfIndex;                     // the host's parameter index -> our parameter id

    // ---- A/B compare ----
    std::shared_ptr<const KeptSound> keepCurrent() const;   // the sound playing now, whole (stateLock)
    // The other side; empty until the first switch. Changed only by setOtherSound, with stateLock
    // and patchLock both held, so either is enough to read it: recording an edit reads it under
    // patchLock alone (see addEdit).
    std::shared_ptr<const KeptSound> otherSound;
    void setOtherSound (std::shared_ptr<const KeptSound> sound);    // (the caller holds stateLock)
    std::atomic<int> compareAt { 0 };
    int compareSteps = 0;                                    // for the steps' keys: no two are joined
    int pastes = 0;                                          // the same, for module pastes

    // ---- tuning ----
    using TuningFiles = SoundTuning;
    TuningFiles tuningFiles;                                 // the tuning the engine plays now (stateLock)
    juce::String useTuning (const TuningFiles&);             // made and sent to the engine; an error, or empty
    juce::String setSoundTuning (const TuningFiles&);        // the sound's own, from the TUNING menu
    void syncTuning();                                       // the engine to the sound's tuning (stateLock)

    // ---- undo ----
    mutable juce::CriticalSection historyLock;
    EditHistory history;
    std::function<juce::uint32()> clock;            // (see setClockForTests)
    juce::uint32 millisecondsNow() const            { return clock ? clock() : juce::Time::getMillisecondCounter(); }
    std::atomic<int> historyChanges { 0 };
    // Goes up with every change the player makes to what is saved, whether undo holds it or not:
    // an edit on the panel or from a learned controller (from its first move, before the mouse is
    // let go), undo and redo, a tuning chosen, A/B copied across, a preset saved. Never while a
    // sound or a session is being put in place, which stateEpoch counts. Together they say
    // whether the sound is still the one it was (revision()): for a state kept to be handed back
    // as it came, and for ASK's answers.
    std::atomic<int> editRevision { 0 };
    juce::int64 revision() const noexcept   { return ((juce::int64) stateEpoch.load() << 32) | (juce::int64) (juce::uint32) editRevision.load(); }
    void edited() noexcept                  { ++editRevision; }
    std::atomic<bool> restoring { false };          // an undo or redo is being put back: nothing is recorded
    std::atomic<bool> editActive { false };         // a change is being collected into pendingEdit (message thread)
    int  editDepth = 0;                             // (stateLock)
    bool clearAfterEdit = false;
    Edit pendingEdit;
    std::atomic<int> stateEpoch { 0 };              // goes up whenever a whole sound is put in place
    std::vector<float> gestureStart;                // parameter values when their gestures began (message thread)
    std::vector<float> gestureLast;                 // ... and where they last moved to in them, 0..1
    std::vector<char>  gestureOpen, gestureWasModified;
    std::vector<char>  gestureMoved;                // the gesture has moved its parameter: an edit, from that move on
    std::vector<int>   gestureEpoch;
    bool controllerGesture = false;                 // the gesture being opened or closed belongs to a MIDI controller
    std::atomic<bool> transportRunning { false };   // the host's song is playing (audio thread writes)

    // ---- MIDI learn ----
    struct ControllerValue
    {
        std::atomic<float> norm { 0.0f };           // where the controller put the parameter, 0..1
        std::atomic<juce::uint32> posted { 0 }, taken { 0 };
        // The message thread passing a value on to the parameter: while it does (writing), how
        // many times it has (writes) and the parameter's own value after the last time (wrote).
        // So the audio thread can tell that from automation.
        std::atomic<bool> writing { false };
        std::atomic<juce::uint32> writes { 0 };
        std::atomic<float> wrote { 0.0f };
        // The parameter's own value when the controller last moved, and `writes` then (set by the
        // audio thread before `posted` goes up); and the `posted` that a newer write of the
        // parameter overtook (automation, a restored value, the panel), once the audio thread saw
        // it. See overtaken.
        std::atomic<float> found { 0.0f };
        std::atomic<juce::uint32> foundWrites { 0 }, superseded { 0 };
    };
    // A controller value not passed on yet (`posted` is `seq`), overtaken by a newer write of the
    // parameter itself: the parameter's own value then stands in the engine, in a saved state and
    // at the next tick. A later move of the controller is newer again, and wins. Any thread.
    bool overtaken (int id, juce::uint32 seq) const noexcept;
    std::unique_ptr<ControllerValue[]> controllerValues;       // one per parameter
    std::atomic<bool> controllersDirty { false };
    std::atomic<int> learnTarget { -1 }, heardController { -1 };
    int lastController = -1;                        // (audio thread) the learnable controller heard last
    std::atomic<int> learnEvents { 0 }, learnedCc { -1 }, learnedParam { -1 };
    juce::uint32 learnStarted = 0;
    juce::uint32 lastSettingsLook = 0;

    // audio thread: parameters a controller has moved and the host has not been told about yet
    std::vector<int> heldIds;
    std::vector<float> heldValue;
    std::vector<float> heldRaw;                     // the parameter's own value when its controller last moved
    std::vector<juce::uint32> heldWrites;           // ... and its ControllerValue::writes then
    std::vector<char> isHeld;

    // message thread: the gestures opened for controllers
    std::vector<int> controllerOpen;
    std::vector<char> controllerIsOpen;
    std::vector<juce::uint32> controllerTouched;

    struct ControllerTimer;
    std::unique_ptr<ControllerTimer> controllerTimer;

    // ---- the on-screen keyboard ----
    struct KeyNote { juce::uint8 note = 0; float velocity = 0.0f; bool on = false; juce::uint32 when = 0; };
    static constexpr int kKeyQueue = 256;
    std::atomic<bool> displayKeysLost { false };    // the audio thread had no room to show a note: the display starts again
    struct KeyboardFeed;
    std::unique_ptr<KeyboardFeed> keyboardFeed;
    juce::AbstractFifo keysToAudio { kKeyQueue }, keysToDisplay { kKeyQueue };
    KeyNote keysToAudioData[kKeyQueue], keysToDisplayData[kKeyQueue];
    bool echoingKeys = false;                       // (message thread) the display is being told; not a note to play
    void showPlayedKeys();                          // message thread: notes the host played, onto the keyboard

    static constexpr int kMaxEvents = 4096;                 // the list's length: a full one is played and started again (processBlock)
    static constexpr int kMaxOptionalEvents = kMaxEvents - 512;     // events that stop no note, in one block: a flood past this is cut off
    std::vector<cno::Event> events;
    std::vector<float> scratch;
    int scratchSize = 0;
    double lastBpm = 120.0;
    bool hostTempoSeen = false;                     // the host has given a tempo: ownTempo is not used (audio thread)

    // preset loads and wavetable imports from the window, one at a time (message thread)
    std::unique_ptr<juce::ThreadPool> loader;
    juce::ThreadPool& loaderPool();
    int pendingPreset = -1;                         // the last one asked for and not loaded yet
    int presetRequests = 0;                         // how many have been asked for: only the last is loaded
    int tableImports[cno::kNumOscs] {};             // the same for the wavetables imported into each oscillator
    bool audioUnitHostToTell = false;               // (message thread) see tellHostStateChanged
    juce::uint32 audioUnitHostToldAt = 0;
    int failedStep = -1, failedStepFrom = -1;       // a preset stepped to that could not be loaded, and the sound's index then
    juce::String loadPresetFrom (const PresetInfo& info, const juce::var& data);

    // a state this version could not read, kept to be handed back as it was (stateLock). Why not:
    // a newer version's (in part: what plays is what this one knows of it), or one of this
    // version's that is damaged, cut short or over one of its limits. otherSide: the sound playing
    // is read, and the other side of A/B is one this version cannot read at all
    enum class Unread { newer, newerInPart, otherSide, damaged };
    void keepUnreadable (const void* data, int sizeInBytes, Unread why);
    bool keepingUnreadable() const;                 // one is kept, and nothing has been changed since (stateLock)
    juce::MemoryBlock unreadableState;
    juce::String unreadableNotice;
    std::atomic<int> loadNotices { 0 };
    juce::String lastLoadNotice;                    // (stateLock)
    juce::int64 unreadableAt = 0;                   // revision() when it came: any edit, of any kind, moves it
    bool otherSideRefused = false;                  // (stateLock) the session last put in place had another side of A/B that could not be read
    double loadSmoothed = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CnoidalProcessor)
};

// Defined by the user interface (Source/UI).
juce::AudioProcessorEditor* createCnoidalEditor (CnoidalProcessor&);

} // namespace cnoidal
