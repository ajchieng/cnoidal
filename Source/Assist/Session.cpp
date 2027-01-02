// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Session.h"

#include "SoundSearch.h"

namespace cnoidal::assist
{

namespace
{
    constexpr int kMaxLogEntries = 200;
    constexpr int kMaxDelivered = 40;

    double now()                                    { return juce::Time::getMillisecondCounterHiRes(); }
    juce::int64 fingerprint (const Sound& sound)    { return juce::JSON::toString (sound.toVar(), true).hashCode64(); }

    // "Ask: warm pad that opens slowly", cut to a length that fits a menu
    juce::String stepNameFor (const juce::String& request)
    {
        const juce::String oneLine = request.replaceCharacters ("\r\n\t", "   ").trim();
        return "Ask: " + (oneLine.length() > 40 ? oneLine.substring (0, 38).trimEnd() + "..." : oneLine);
    }

    Session::Entry entry (Session::Entry::Kind kind, const juce::String& text)
    {
        Session::Entry e;
        e.kind = kind;
        e.text = text;
        return e;
    }
}

// =============================================================================================
Session::Session (const PresetManager& p)
    : juce::Thread ("Cnoidal ask"), presets (p), server (std::make_unique<ModelServer>()),
      searchServer (std::make_unique<ModelServer> (ModelServer::Config::searchFromEnvironment()))
{
    client = std::make_unique<LocalServerClient> (server->config().port);
    server->giveUpWhen ([this] { return threadShouldExit(); });       // (so closing the window does not wait for a STOP or a slow look)
    searchServer->giveUpWhen ([this] { return threadShouldExit(); });
    shown.modelName = server->modelName();
    shown.modelProgram = server->programPath();
    shown.modelGigabytes = server->modelGigabytes();
}

Session::~Session()
{
    // The thread stops first: until it has, it may still finish a request and ask for the hand-over.
    // It is waited for however long it takes. Every wait of its own ends when it is told to stop;
    // and after a limit (it was 30 s) JUCE "kills" a thread that is still running, which on a
    // starved machine left it reading the factory sounds in a session that was gone.
    cancelled.store (true);
    client->cancel();
    signalThreadShouldExit();
    notify();
    stopThread (-1);
    cancelPendingUpdate();
    server->leave();                        // the last Cnoidal to close takes a model that START began with it
    if (searchServer != nullptr)
        searchServer->leave();              // and the sound search beside it
}

void Session::useForTests (std::unique_ptr<ModelClient> scripted, const ModelServer::Config& config)
{
    jassert (! isThreadRunning());
    testing = scripted != nullptr;
    server = std::make_unique<ModelServer> (config);
    server->giveUpWhen ([this] { return threadShouldExit(); });
    if (scripted != nullptr)
        client = std::move (scripted);
    else
        client = std::make_unique<LocalServerClient> (config.port);
    searchServer.reset();

    const juce::ScopedLock sl (lock);
    shown.modelName = server->modelName();
    shown.modelProgram = server->programPath();
    shown.modelGigabytes = server->modelGigabytes();
    shown.modelKnown = false;
}

void Session::useSearchForTests (const ModelServer::Config& config)
{
    jassert (! isThreadRunning());
    searchServer = std::make_unique<ModelServer> (config);
    searchServer->giveUpWhen ([this] { return threadShouldExit(); });
}

void Session::pinModelForTests (const ModelServer::Status& status, bool reading, double gigabytes)
{
    pinned.store (true);
    {
        const juce::ScopedLock sl (lock);
        if (gigabytes > 0.0)
            shown.modelGigabytes = gigabytes;
        shown.model = status;
        shown.modelKnown = true;
        shown.modelReading = reading;
        shown.modelSince = now() - 12000.0;
    }
    touched();
}

void Session::wake()
{
    if (! isThreadRunning())
        startThread (juce::Thread::Priority::low);
    notify();
}

// ---- message thread --------------------------------------------------------------------------
bool Session::ask (const juce::String& text, Mode mode, const Sound& inTheSynth)
{
    const juce::String request = text.trim();
    if (request.isEmpty())
        return false;

    Job job;
    job.kind = Job::Kind::ask;
    job.request = request;
    job.mode = mode;
    job.revision = soundRevision ? soundRevision() : 0;
    for (const auto& info : presets.presets())
        if (info.factory)
            job.factory.add (info);

    juce::int64 print = 0;
    if (mode == Mode::changeSound)
    {
        job.sound = inTheSynth;
        print = fingerprint (inTheSynth);
    }

    {
        const juce::ScopedLock sl (lock);
        if (shown.busy)
            return false;

        // What was asked for on the way to this sound, if it is one of ours: the very sound, or
        // one of that name that has been worked on by hand since.
        if (mode == Mode::changeSound)
        {
            const Delivered* match = nullptr;
            for (auto it = delivered.rbegin(); it != delivered.rend() && match == nullptr; ++it)
                if (it->fingerprint == print) match = &*it;
            for (auto it = delivered.rbegin(); it != delivered.rend() && match == nullptr; ++it)
                if (it->name == inTheSynth.patch.name) match = &*it;
            if (match != nullptr)
                job.earlier = match->requests;
        }

        // the candidates were for the last new sound's request: asking for anything else ends them
        // (a new sound finds its own)
        shown.candidates.clear();
        shown.candidateRequest.clear();
        shown.candidateChosen.clear();
        made.clear();
        queue (std::move (job));
    }

    touched();
    wake();
    return true;
}

void Session::queue (Job job)
{
    if (job.kind == Job::Kind::ask)
    {
        Entry e = entry (Entry::Kind::request, job.request);
        e.startedFrom = job.startName;
        shown.log.push_back (std::move (e));
        while ((int) shown.log.size() > kMaxLogEntries)
            shown.log.erase (shown.log.begin());
    }

    held.reset();                           // asking for something else leaves a sound that was held behind
    shown.stopNeedsConfirm = false;
    shown.held = false;
    shown.heldName.clear();

    shown.busy = true;
    shown.stage = "prepare";
    shown.busySince = now();
    cancelled.store (false);                // before the job can be seen, or an earlier CANCEL could be taken for this one's
    jobs.push_back (std::move (job));
}

bool Session::tryCandidate (const juce::String& name)
{
    Job job;
    job.kind = Job::Kind::ask;
    job.mode = Mode::newSound;
    job.startName = name;
    job.revision = soundRevision ? soundRevision() : 0;
    for (const auto& info : presets.presets())
        if (info.factory)
            job.factory.add (info);

    bool stopRunning = false;
    {
        const juce::ScopedLock sl (lock);
        const bool known = std::any_of (shown.candidates.begin(), shown.candidates.end(), [&name] (const Candidate& c) { return c.name == name; });
        if (! known || name == shown.candidateChosen)
            return false;
        job.request = shown.candidateRequest;
        if (made.count (name) > 0)
            job.kind = Job::Kind::reload;

        if (shown.busy)
        {
            // A new sound is still waiting behind START, or being made: this one takes its place.
            // A change to a sound is not given up on for it.
            const auto waiting = std::find_if (jobs.begin(), jobs.end(), [] (const Job& j) { return j.kind == Job::Kind::ask || j.kind == Job::Kind::reload; });
            if (waiting != jobs.end())
            {
                if (waiting->mode != Mode::newSound)
                    return false;
                jobs.erase (waiting);
                shown.log.push_back (entry (Entry::Kind::note, "Stopped, to begin from " + name + " instead."));
                queue (std::move (job));
            }
            else if (working && workingOnNewSound)
            {
                switchTo = std::move (job);             // taken up as soon as the one under way has stopped (finish)
                cancelled.store (true);
                stopRunning = true;
            }
            else
            {
                return false;
            }
        }
        else
        {
            queue (std::move (job));
        }
        shown.candidateChosen = name;
    }

    if (stopRunning)
        client->cancel();                   // the request under way, whichever wait it is in
    touched();
    wake();
    return true;
}

juce::String Session::switching() const
{
    const juce::ScopedLock sl (lock);
    return switchTo.has_value() ? switchTo->startName : juce::String();
}

void Session::cancel()
{
    {
        const juce::ScopedLock sl (lock);
        if (! shown.busy)
            return;
        if (switchTo.has_value())           // a candidate waiting to take over is called off with it
        {
            switchTo.reset();
            shown.candidateChosen = startUnderWay;
        }

        // Still waiting behind START: it is taken out of the queue, and the start goes on.
        for (auto it = jobs.begin(); it != jobs.end(); ++it)
            if (it->kind == Job::Kind::ask)
            {
                jobs.erase (it);
                shown.busy = false;
                shown.stage.clear();
                shown.log.push_back (entry (Entry::Kind::note, "Cancelled. The sound in the synth was left as it is."));
                while ((int) shown.log.size() > kMaxLogEntries)
                    shown.log.erase (shown.log.begin());
                touched();
                return;
            }
        cancelled.store (true);
        // A starting sound on its way to the message thread is not put in after CANCEL has
        // returned (it was: the patch changed a moment after CANCEL, with the message saying it
        // had been left as it was). One already in the synth stays, as the manual says.
        early.reset();
    }
    client->cancel();                       // the request under way, whichever wait it is in
    notify();
}

void Session::startModel()
{
    Job job;
    job.kind = Job::Kind::start;
    for (const auto& info : presets.presets())
        if (info.factory)
            job.factory.add (info);
    {
        const juce::ScopedLock sl (lock);
        for (const auto& waiting : jobs)
            if (waiting.kind == Job::Kind::start)
                return;
        shown.modelBusy = true;
        stopAsked.store (false);            // (before the job can be seen)
        jobs.push_back (std::move (job));
    }
    touched();
    wake();
}

void Session::stopModel (bool forEveryone)
{
    // Somebody else is using the model too (another window, the standalone application): STOP
    // would cut them off, so it asks first.
    if (! forEveryone && server->othersUsing())
    {
        {
            const juce::ScopedLock sl (lock);
            shown.stopNeedsConfirm = true;
            shown.log.push_back (entry (Entry::Kind::note, "Another Cnoidal is using the model too, and STOP would cut it off. "
                                                           "STOP FOR ALL stops it for every one of them."));
            while ((int) shown.log.size() > kMaxLogEntries)
                shown.log.erase (shown.log.begin());
        }
        touched();
        return;
    }
    {
        const juce::ScopedLock sl (lock);
        shown.stopNeedsConfirm = false;
    }

    cancel();                               // a request that is under way has nothing left to talk to
    Job job;
    job.kind = Job::Kind::stop;
    {
        const juce::ScopedLock sl (lock);
        for (const auto& waiting : jobs)
            if (waiting.kind == Job::Kind::stop)
                return;
        shown.modelBusy = true;
        shown.modelStopping = true;
        stopAsked.store (true);
        jobs.push_back (std::move (job));
    }
    client->cancel();                       // the reference being read after START, too
    touched();
    wake();
}

void Session::useStranger()
{
    trustAsked.store (true);
    wake();
}

void Session::watchModel (bool watch)
{
    watching.store (watch);
    if (watch)
        wake();
}

Session::View Session::view() const
{
    const juce::ScopedLock sl (lock);
    return shown;
}

bool Session::isIdle() const
{
    const juce::ScopedLock sl (lock);
    return jobs.empty() && ! working && ! shown.busy && ! shown.modelBusy && ! finished.has_value() && ! early.has_value() && ! switchTo.has_value();
}

void Session::handleAsyncUpdate()
{
    // A new sound's starting sound, chosen a second or so after the request: into the synth while
    // the changes are written, so that there is something to play at once. Only if nothing has
    // changed the synth's sound since the request was sent; otherwise it waits for the answer.
    std::optional<Sound> start;
    juce::String startStep;
    {
        const juce::ScopedLock sl (lock);
        if (early.has_value() && ! cancelled.load() && (! soundRevision || soundRevision() == earlyRevision))
        {
            start.swap (early);
            startStep = earlyName;
            earlyLoadedJob = earlyJob;      // (said before the lock goes: the request's thread asks whether it went in)
            shown.playing = start->patch.name;
        }
        early.reset();
    }
    if (start.has_value())
    {
        if (onSound)
            onSound (*start, startStep, false);
        earlyLoadedRevision = soundRevision ? soundRevision() : 0;
    }

    std::optional<Sound> sound;
    juce::String name;
    juce::int64 revision = 0;
    bool afterStart = false;
    {
        const juce::ScopedLock sl (lock);
        sound.swap (finished);
        name = finishedName;
        revision = finishedRevision;
        afterStart = sound.has_value() && finishedJob == earlyLoadedJob;
    }

    if (sound.has_value())
    {
        // The answer was a long time coming. If the sound in the synth is no longer the one the
        // request was sent from (or, for a new sound, the starting sound that went in while it
        // was written), loading the answer would throw away whatever was done to it in the
        // meantime (and undo cannot always bring that back): the player decides.
        if (soundRevision && soundRevision() != (afterStart ? earlyLoadedRevision : revision))
        {
            const juce::ScopedLock sl (lock);
            shown.held = true;
            shown.heldName = sound->patch.name;
            shown.log.push_back (entry (Entry::Kind::note, "The sound in the synth changed while this one was being made, so it has not been loaded. "
                                                           "LOAD IT puts it in the synth, KEEP MINE leaves the synth as it is."));
            while ((int) shown.log.size() > kMaxLogEntries)
                shown.log.erase (shown.log.begin());
            held = std::move (sound);
            heldStep = name;
        }
        else if (onSound)
            onSound (*sound, name, afterStart);
    }
    touched();
}

void Session::loadHeld()
{
    std::optional<Sound> sound;
    juce::String name;
    {
        const juce::ScopedLock sl (lock);
        sound.swap (held);
        name = heldStep;
        shown.held = false;
        shown.heldName.clear();
    }
    if (sound.has_value() && onSound)
        onSound (*sound, name, false);
    touched();
}

void Session::keepMine()
{
    {
        const juce::ScopedLock sl (lock);
        if (! held.has_value())
            return;
        held.reset();
        shown.held = false;
        shown.heldName.clear();
        shown.log.push_back (entry (Entry::Kind::note, "Kept the sound in the synth. The new one was not loaded."));
        while ((int) shown.log.size() > kMaxLogEntries)
            shown.log.erase (shown.log.begin());
    }
    touched();
}

// ---- the session's own thread ------------------------------------------------------------------
void Session::run()
{
    while (! threadShouldExit())
    {
        Job job;
        {
            const juce::ScopedLock sl (lock);
            if (! jobs.empty())
            {
                job = std::move (jobs.front());
                jobs.pop_front();
                working = true;
                workingOnNewSound = (job.kind == Job::Kind::ask && job.mode == Mode::newSound) || job.kind == Job::Kind::reload;
            }
        }

        if (job.kind != Job::Kind::none)
        {
            perform (job);
            const juce::ScopedLock sl (lock);
            working = false;
            continue;
        }

        if (watching.load() && now() >= nextLook)
            lookAtModel();
        wait (watching.load() ? 250 : -1);
    }
}

void Session::setStage (const juce::String& stage)
{
    {
        const juce::ScopedLock sl (lock);
        if (shown.stage == stage)
            return;
        shown.stage = stage;
    }
    touched();
}

void Session::add (Entry e)
{
    {
        const juce::ScopedLock sl (lock);
        shown.log.push_back (std::move (e));
        while ((int) shown.log.size() > kMaxLogEntries)
            shown.log.erase (shown.log.begin());
    }
    touched();
}

void Session::finish()
{
    {
        const juce::ScopedLock sl (lock);
        shown.playing.clear();
        if (switchTo.has_value())           // another candidate was chosen while this one was being made: its turn
        {
            Job next = std::move (*switchTo);
            switchTo.reset();
            queue (std::move (next));       // (the page stays busy, with a new request line and clock)
        }
        else
        {
            shown.busy = false;
            shown.stage.clear();
        }
    }
    touched();
}

void Session::lookAtModel()
{
    if (pinned.load())
        return;
    if (trustAsked.exchange (false))
        server->trustStranger (true);
    ModelServer::Status status = server->check();

    // A model that START began, asleep, that nobody is using any more (whoever used it closed or
    // crashed without stopping it): it goes, rather than hold its memory until someone finds it.
    if (! testing && server->retireIfOrphaned (status))
        status = server->check();
    const bool settled = status.state != ModelServer::State::loading;
    nextLook = now() + (settled ? 2500.0 : 700.0);

    // The sound search: only looked at, and only used, as a server that START or the script began
    // (there is no USE IT for it). One left asleep with nobody using it goes, as above.
    ModelServer::Status search;
    bool searchInstalled = false;
    if (searchServer != nullptr)
    {
        search = searchServer->check();
        if (! testing && searchServer->retireIfOrphaned (search))
            search = searchServer->check();
        searchInstalled = searchServer->config().model.existsAsFile();
    }

    {
        const juce::ScopedLock sl (lock);
        const bool searchSame = shown.search == search && shown.searchInstalled == searchInstalled;
        shown.search = search;
        shown.searchInstalled = searchInstalled;
        if (shown.modelKnown && shown.model == status)
        {
            if (! searchSame)
                touched();
            return;
        }
        if (! shown.modelKnown || shown.model.state != status.state)
        {
            shown.modelSince = now();
            shown.stopNeedsConfirm = false;
        }
        shown.model = status;
        shown.modelKnown = true;
        shown.modelName = server->modelName();
        shown.modelProgram = server->programPath();
    shown.modelProgram = server->programPath();
        shown.modelGigabytes = server->modelGigabytes();
    }
    touched();
}

// A request's place in the sound map, from the sound search's server, for the sounds ASK offers.
// Empty when there is none to ask (not installed, stopped, a stranger on its port, no answer within
// 2 s) or no map: ASK then goes by words alone.
std::vector<float> Session::soundOf (const juce::String& request)
{
    const auto map = SoundMap::factory();
    if (searchServer == nullptr || map == nullptr)
        return {};
    const ModelServer::Status search = searchServer->check();
    if (! search.answers() || search.trusted || search.pid <= 0)
        return {};
    return map->requestVector (firstTokenOf (search.port, searchServer->key(), request, 2000));
}

bool Session::prepareTools (const juce::Array<PresetInfo>& factory)
{
    if (designer != nullptr)
        return true;

    std::vector<CatalogEntry> catalog;
    for (const auto& info : factory)
    {
        if (threadShouldExit())             // (the session is closing: it does not read the other 500 first)
            return false;
        juce::String error;
        Sound sound;
        if (Sound::fromVar (presets.load (info, error), sound, error) && ! usesSequencers (sound))
            catalog.push_back ({ info.name, info.category, sound.patch.notes, sound, info.pack, info.tags });
    }
    if (catalog.empty())
        return false;

    player = std::make_unique<EnginePlayer>();
    player->shouldStop = [this] { return threadShouldExit() || cancelled.load(); };
    designer = std::make_unique<SoundDesigner> (*client, std::move (catalog), [this] (Sound& sound)
    {
        setStage ("listen");
        return hear (*player, sound);
    });
    designer->useSoundMap (SoundMap::factory());
    designer->hearRequest = [this] (const juce::String& request) { return soundOf (request); };
    return true;
}

// The model reads the reference once each time it is loaded and the server keeps it, so every
// request after is quick to start.
bool Session::readReference (bool afterSleep)
{
    setStage (afterSleep ? "wake" : "reference");
    {
        const juce::ScopedLock sl (lock);
        shown.modelReading = true;
        shown.modelSince = now();
    }
    touched();
    const ModelReply reply = readOrRestore();
    {
        const juce::ScopedLock sl (lock);
        shown.modelReading = false;
    }
    lookAtModel();                          // it may have been asleep: it is not any more
    touched();
    if (! reply.ok)
    {
        if (! reply.cancelled && ! cancelled.load())        // (a cancelled request says so itself: performAsk)
            add (entry (Entry::Kind::error, "The model did not answer: " + reply.error));
        return false;
    }
    const juce::ScopedLock sl (lock);
    readFor = shown.model.pid;
    return true;
}

// The model's read of the reference, put back from the file of an earlier read where there is
// one (a fraction of a second), otherwise read now (tens of seconds) and kept in a file for next
// time. Only with a server that Cnoidal or its script began: a stranger keeps its files somewhere
// else, if anywhere, and may run another model under the same name. The file holds the
// reference and nothing the player typed: it is saved straight after the reading, before any
// request.
ModelReply Session::readOrRestore()
{
    bool stranger = false;
    {
        const juce::ScopedLock sl (lock);
        stranger = shown.model.trusted;
    }
    const juce::String file = stranger ? juce::String() : savedReadName();
    if (file.isNotEmpty() && client->restoreRead (file))
    {
        ModelReply restored;
        restored.ok = true;
        return restored;
    }
    const ModelReply reply = designer->warmUp();
    if (reply.ok && file.isNotEmpty() && client->saveRead (file))
        forgetOtherReads (file);
    return reply;
}

juce::String Session::savedReadName() const
{
    const ModelServer::Config& c = server->config();
    juce::String identity;
    identity << designer->warmUpText() << "\n"
             << c.model.getFullPathName() << "|" << c.model.getSize() << "|" << c.model.getLastModificationTime().toMilliseconds() << "\n"
             << c.program.getFullPathName() << "|" << c.program.getLastModificationTime().toMilliseconds() << "\n"
             << c.context;
    return "cnoidal-read-" + juce::String::toHexString (identity.hashCode64()) + ".bin";
}

// A gigabyte or two each: only the one that fits the reference, the model and the program now stays.
void Session::forgetOtherReads (const juce::String& keep) const
{
    for (const auto& file : server->config().readsFolder().findChildFiles (juce::File::findFiles, false, "cnoidal-read-*.bin"))
        if (file.getFileName() != keep)
            file.deleteFile();
}

bool Session::waitForModel()
{
    for (int waited = 0; waited < 10 * 60 * 1000; waited += 500)
    {
        lookAtModel();
        ModelServer::Status status;
        {
            const juce::ScopedLock sl (lock);
            status = shown.model;
        }

        using State = ModelServer::State;
        switch (status.state)
        {
            case State::ready:
            case State::asleep:
                return true;

            case State::loading:
                setStage ("wait");
                if (cancelled.load() || threadShouldExit())
                    return false;                               // (a cancelled request says so itself: performAsk)
                wait (500);
                continue;

            case State::stopped:
                add (entry (Entry::Kind::error, ModelServer::canStart() ? "The model is not running. Press START, then ask again."
                                                                        : "The model is not running. Start llama-server on this computer, then ask again."));
                return false;
            case State::notInstalled:
                add (entry (Entry::Kind::error, "The program that runs the model (llama-server) is not installed on this computer."));
                return false;
            case State::noModel:
                add (entry (Entry::Kind::error, "There is no model file at " + status.detail));
                return false;
            case State::failed:
                add (entry (Entry::Kind::error, "The model could not be started: " + status.detail));
                return false;
            case State::stranger:
                if (status.canStop)                             // Cnoidal's own, started with another model or key
                    add (entry (Entry::Kind::error, "The model server on port " + juce::String (status.port) + " was started by Cnoidal or its script with other settings"
                                                        + (status.detail.isNotEmpty() ? " (" + status.detail + ")" : juce::String())
                                                        + ", so your request was not sent to it. STOP it, then START runs the model this window is set up for."));
                else
                    add (entry (Entry::Kind::error, "Something answers on port " + juce::String (status.port) + " that was not started by Cnoidal or its script"
                                                        + (status.detail.isNotEmpty() ? " (" + status.detail + ")" : juce::String())
                                                        + ", so your request was not sent to it. USE IT sends requests to it anyway"
                                                        + (ModelServer::canStart() ? "; START runs the model beside it." : ".")));
                return false;
        }
    }
    add (entry (Entry::Kind::error, "The model is still loading after ten minutes."));
    return false;
}

void Session::perform (Job& job)
{
    if (job.kind == Job::Kind::ask)
    {
        performAsk (job);
        return;
    }

    if (job.kind == Job::Kind::reload)
    {
        performReload (job);
        return;
    }

    if (job.kind == Job::Kind::start)
    {
        client->resume();                   // an earlier CANCEL must not call off this start's reading
        if (stopAsked.load())
            client->cancel();
        server->holdLease();                // this Cnoidal uses the model from now on
        const juce::String error = server->start();

        // The sound search beside it, where its file is. Quietly: without it, ASK goes by words
        // alone, and the page says so.
        if (error.isEmpty() && searchServer != nullptr && searchServer->config().model.existsAsFile())
        {
            searchServer->holdLease();
            searchServer->start();
        }
        lookAtModel();
        if (error.isNotEmpty())
            add (entry (Entry::Kind::error, error));

        // Wait until it answers, then have it read the reference, so that the first request does
        // not have to wait for either.
        ModelServer::State state = ModelServer::State::failed;
        while (error.isEmpty() && ! threadShouldExit() && ! stopAsked.load())
        {
            lookAtModel();
            {
                const juce::ScopedLock sl (lock);
                state = shown.model.state;
            }
            if (state != ModelServer::State::loading)
                break;
            wait (500);
        }

        if (error.isEmpty() && state == ModelServer::State::ready && ! testing && ! stopAsked.load() && prepareTools (job.factory))
        {
            {
                const juce::ScopedLock sl (lock);
                client->setEndpoint (shown.model.port, server->key());
            }
            {
                const juce::ScopedLock sl (lock);
                shown.modelReading = true;
                shown.modelSince = now();
            }
            touched();
            const ModelReply reply = readOrRestore();
            const juce::ScopedLock sl (lock);
            if (reply.ok)
                readFor = shown.model.pid;
            shown.modelReading = false;
        }

        {
            const juce::ScopedLock sl (lock);
            shown.modelBusy = false;
            shown.modelReading = false;
        }
        touched();
        return;
    }

    if (job.kind == Job::Kind::stop)
    {
        const juce::String error = server->stop();
        if (searchServer != nullptr)
            searchServer->stop();           // (what it says does not matter: ASK goes by words without it)
        readFor = -1;
        stopAsked.store (false);
        lookAtModel();
        if (error.isNotEmpty())
            add (entry (Entry::Kind::error, error));
        {
            const juce::ScopedLock sl (lock);
            shown.modelBusy = false;
            shown.modelStopping = false;
        }
        touched();
    }
}

void Session::performAsk (Job& job)
{
    const juce::String gaveUp = "Cancelled. The sound in the synth was left as it is.";
    client->resume();
    if (cancelled.load())                   // (looked at after resume(), so a CANCEL in between still reaches the client)
    {
        if (switching().isEmpty())
            add (entry (Entry::Kind::note, gaveUp));
        finish();
        return;
    }

    setStage ("prepare");
    if (pauseForTests)
        pauseForTests ("prepare");
    if (! prepareTools (job.factory))
    {
        if (! threadShouldExit())           // (closing is not an error, and nobody is left to read it)
            add (entry (Entry::Kind::error, "The factory sounds could not be read."));
        finish();
        return;
    }

    const juce::int64 number = ++requestsTaken;

    // A request with no model to write it changes nothing (waitForModel says why). Where there is
    // one, even asleep or still loading, a starting sound the player chose goes in before it is
    // waited for.
    bool modelThere = true;
    if (! testing)
    {
        server->holdLease();
        lookAtModel();
        const juce::ScopedLock sl (lock);
        using State = ModelServer::State;
        const State state = shown.model.state;
        modelThere = state == State::ready || state == State::asleep || state == State::loading;
    }

    // ---- a new sound begins as the factory sound the model picks, which goes into the synth as
    // soon as it is picked (designer->ask says when, below), or as the candidate the player chose
    // from 3 MORE. That one needs no model, so it goes in at once, before the model is even
    // waited for. Either plays while the changes are written.
    const bool chosenStart = job.mode == Mode::newSound && job.startName.isNotEmpty();
    juce::String start;
    const auto putIn = [&] (const Sound& sound, const juce::String& name)
    {
        start = name;
        if (pauseForTests)
            pauseForTests ("start");
        {
            const juce::ScopedLock sl (lock);
            if (cancelled.load())           // (CANCEL, or another candidate, since: it is not handed over)
                return;
            shown.candidateChosen = name;
            startUnderWay = name;
            early = sound;
            earlyName = stepNameFor (job.request);
            earlyRevision = job.revision;
            earlyJob = number;
        }
        touched();
        triggerAsyncUpdate();
    };
    const auto begin = [&]
    {
        const CatalogEntry* chosen = designer->find (job.startName);
        if (chosen == nullptr)
            return false;
        putIn (SoundDesigner::asStart (*chosen), chosen->name);
        return true;
    };
    // the model's pick, and with it this request's own candidates: the pick, then the best word matches
    const SoundDesigner::Started picked = [&] (const Sound& sound, const juce::String& name, const juce::StringArray& names)
    {
        {
            const juce::ScopedLock sl (lock);
            shown.candidates.clear();
            for (const auto& n : names)
                if (const auto* e = designer->find (n))
                    shown.candidates.push_back ({ e->name, e->category, false });
            shown.candidateRequest = job.request;
            shown.candidateChosen = name;   // (with the list, so the page never shows the pick among 3 MORE)
            made.clear();
        }
        putIn (sound, name);
    };
    const juce::String noStart = "The factory sound " + job.startName + " could not be found.";
    if (chosenStart && modelThere && ! begin())
    {
        add (entry (Entry::Kind::error, noStart));
        finish();
        return;
    }

    // Once the request is over, a starting sound not loaded yet is not loaded: the answer replaces
    // it, or there is none. One that went in stays, whatever happened next, and the messages say so.
    bool startIn = false;
    const auto over = [&]
    {
        const juce::ScopedLock sl (lock);
        early.reset();
        startIn = earlyLoadedJob == number;
    };
    const auto told = [&] (const juce::String& message)
    {
        if (! startIn)
            return message;
        const juce::String leftAsItIs = "The sound in the synth was left as it is.";
        const juce::String stays = "The starting sound, " + start + ", stays in the synth: undo goes back to the sound from before.";
        if (message.isEmpty())
            return stays;
        return message.contains (leftAsItIs) ? message.replace (leftAsItIs, stays) : message + " " + stays;
    };
    // Given up on, by CANCEL or for another candidate (which then says so itself).
    const auto givenUp = [&]
    {
        const juce::String next = switching();
        if (next.isNotEmpty())
            add (entry (Entry::Kind::note, "Stopped, to begin from " + next + " instead."));
        else if (! threadShouldExit())
            add (entry (Entry::Kind::note, told (gaveUp)));
    };
    // The model could not be reached, and has said why (or it was cancelled).
    const auto noModel = [&]
    {
        over();
        if (cancelled.load() || threadShouldExit())
            givenUp();
        else if (startIn)
            add (entry (Entry::Kind::note, told ({})));
        finish();
    };

    if (! testing)
    {
        if (! waitForModel())
        {
            noModel();
            return;
        }
        ModelServer::Status status;
        {
            const juce::ScopedLock sl (lock);
            status = shown.model;
        }
        client->setEndpoint (status.port, server->key());
        const bool asleep = status.state == ModelServer::State::asleep;
        if ((asleep || readFor != status.pid) && ! readReference (asleep))
        {
            noModel();
            return;
        }
    }

    if (chosenStart && start.isEmpty() && ! begin())      // (the model came while it was waited for)
    {
        add (entry (Entry::Kind::error, noStart));
        finish();
        return;
    }
    if (chosenStart)
        designer->startNewFrom (start);
    else if (job.mode == Mode::newSound)
        designer->startNew();
    else
        designer->startFrom (job.sound, job.earlier);

    const Turn turn = designer->ask (job.request, [this] (const juce::String& stage, const juce::String&) { setStage (stage); }, picked);
    over();

    if (turn.cancelled || cancelled.load())
    {
        if (turn.ok && ! designer->undo())          // it finished just as it was called off: forget the result
            designer->startNew();
        givenUp();
    }
    else if (! turn.ok)
    {
        add (entry (Entry::Kind::error, told (turn.error)));
    }
    else
    {
        const Sound& sound = designer->sound();

        // the level is set by measurement after every request: that is not something the model changed
        std::vector<Change> list;
        for (const auto& change : turn.changes)
            if (! (change.kind == Change::Kind::Setting && change.param == cno::pid::MasterVolume))
                list.push_back (change);

        Entry reply = entry (Entry::Kind::reply, turn.report.plan);
        reply.startedFrom = turn.startedFrom;
        reply.soundName = sound.patch.name;
        reply.changes = (int) list.size();
        reply.repairs = turn.repairs;
        reply.problems = turn.problems;
        reply.missed = turn.missed;

        juce::StringArray requests = job.earlier;
        requests.add (job.request);
        if (requests.size() > SoundDesigner::kMaxEarlier)
            requests.removeRange (0, requests.size() - SoundDesigner::kMaxEarlier);
        const juce::int64 print = fingerprint (sound);

        // Handed over only if the request has not been called off since it was looked at above,
        // and in one step with the page going idle: a CANCEL before this is obeyed (nothing is
        // handed over, and the conversation says so), and one after it finds nothing under way.
        bool calledOff = false;
        {
            const juce::ScopedLock sl (lock);
            calledOff = cancelled.load();
            if (! calledOff)
            {
                reply.seconds = (now() - shown.busySince) / 1000.0;
                shown.log.push_back (std::move (reply));
                shown.changes = std::move (list);
                shown.heard = turn.heard;
                shown.heardName = sound.patch.name;

                delivered.push_back ({ print, sound.patch.name, requests });
                while ((int) delivered.size() > kMaxDelivered)
                    delivered.pop_front();

                // kept, so that going back to this candidate is instant
                if (job.mode == Mode::newSound && job.request == shown.candidateRequest)
                {
                    made[turn.startedFrom] = { sound, shown.changes, turn.heard, print };
                    for (auto& c : shown.candidates)
                        if (c.name == turn.startedFrom) c.made = true;
                }

                finished = sound;
                finishedName = stepNameFor (job.request);
                finishedRevision = job.revision;
                finishedJob = number;
                finish();                           // (under the same lock: see above)
            }
        }
        if (calledOff)
        {
            if (! designer->undo())                 // (as for a reply that came just as it was called off)
                designer->startNew();
            givenUp();
            finish();
            return;
        }
        touched();
        triggerAsyncUpdate();
        return;
    }
    finish();
}

// A candidate made into a sound earlier goes back into the synth, with no model.
void Session::performReload (Job& job)
{
    {
        const juce::ScopedLock sl (lock);
        const auto it = made.find (job.startName);
        if (it != made.end() && ! cancelled.load())         // (called off already: nothing is handed over)
        {
            const Made& m = it->second;
            shown.changes = m.changes;
            shown.heard = m.heard;
            shown.heardName = m.sound.patch.name;
            shown.candidateChosen = job.startName;
            shown.log.push_back (entry (Entry::Kind::note, "Back to " + m.sound.patch.name + ", made from " + job.startName + "."));
            while ((int) shown.log.size() > kMaxLogEntries)
                shown.log.erase (shown.log.begin());

            delivered.push_back ({ m.print, m.sound.patch.name, { job.request } });
            while ((int) delivered.size() > kMaxDelivered)
                delivered.pop_front();

            finished = m.sound;
            finishedName = stepNameFor (job.request);
            finishedRevision = job.revision;
            finishedJob = ++requestsTaken;
        }
        else if (cancelled.load() && ! switchTo.has_value())
        {
            shown.log.push_back (entry (Entry::Kind::note, "Cancelled. The sound in the synth was left as it is."));
            while ((int) shown.log.size() > kMaxLogEntries)
                shown.log.erase (shown.log.begin());
        }
    }
    touched();
    triggerAsyncUpdate();
    finish();
}

} // namespace cnoidal::assist
