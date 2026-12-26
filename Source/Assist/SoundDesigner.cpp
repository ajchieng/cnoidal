#include "SoundDesigner.h"

#include "SoundCheck.h"

namespace cnoidal::assist
{

juce::String Heard::asText() const
{
    if (! played)  return "it could not be loaded";
    if (! finite)  return "its output is not a valid signal";
    if (silent)    return "it is silent when a key is played";

    juce::String t;
    t << "a held note reaches half its loudest level after " << juce::String (juce::roundToInt (speakMs)) << " ms; "
      << "it rings for " << (tailSeconds >= 14.9 ? juce::String ("more than 15") : juce::String (tailSeconds, 1)) << " s after the key is let go, echoes and reverb included; "
      << "its energy is centred at " << juce::String (juce::roundToInt (centreHz)) << " Hz (higher is brighter); ";
    if (clarity >= 0.5)
        t << "it is " << juce::String (std::abs (pitchOffset), 2) << " semitones " << (pitchOffset >= 0.0 ? "above" : "below") << " the key played";
    else
        t << "it has no clear pitch";
    return t;
}

// =============================================================================================
SoundDesigner::SoundDesigner (ModelClient& m, std::vector<CatalogEntry> factorySounds, Listener listener)
    : model (m), factory (std::move (factorySounds)), listen (std::move (listener)), grammar (replyGrammar())
{
    // The fixed part of every request: the reference, then the sounds that can be started from.
    // It never changes within a session, so a model server reads it once and keeps it.
    system = referenceText();
    system << "\nFACTORY SOUNDS (possible starting points), by category, as name: description\n";
    juce::String category;
    for (const auto& entry : factory)
    {
        if (entry.category != category)
        {
            category = entry.category;
            system << category << "\n";
        }
        system << "  " << entry.name << ": " << entry.notes << "\n";
    }
}

const CatalogEntry* SoundDesigner::find (const juce::String& name) const
{
    for (const auto& entry : factory)
        if (entry.name == name) return &entry;
    return nullptr;
}

void SoundDesigner::count (Turn& turn, const ModelReply& reply) const
{
    ++turn.calls;
    turn.promptTokens += reply.promptTokens;
    turn.cachedTokens += reply.cachedTokens;
    turn.replyTokens += reply.replyTokens;
    turn.modelSeconds += reply.seconds;
}

void SoundDesigner::startNew()
{
    current.reset();
    lastHeard = {};
    requests.clear();
    undoSteps.clear();
}

void SoundDesigner::startFrom (const Sound& sound)
{
    startNew();
    current = sound;
    if (listen) lastHeard = listen (*current);
}

bool SoundDesigner::undo()
{
    if (undoSteps.empty()) return false;
    current = undoSteps.back().sound;
    lastHeard = undoSteps.back().heard;
    requests = undoSteps.back().requests;
    undoSteps.pop_back();
    return true;
}

ModelReply SoundDesigner::warmUp()
{
    ModelRequest q;
    q.messages.push_back ({ "system", system });
    q.messages.push_back ({ "user", "Reply with the single word: ready" });
    q.maxTokens = 4;
    q.temperature = 0.0;
    return model.complete (q);
}

// =============================================================================================
Turn SoundDesigner::ask (const juce::String& request, const Progress& progress)
{
    Turn turn;
    turn.request = request;
    const double started = juce::Time::getMillisecondCounterHiRes();
    const auto done = [&turn, started] (bool ok, const juce::String& error = {})
    {
        turn.ok = ok;
        turn.error = error;
        turn.seconds = (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0;
        return turn;
    };

    Sound working;
    Heard heardNow = lastHeard;
    const bool fresh = ! current.has_value();

    if (fresh)
    {
        // ---- which factory sound to begin from ------------------------------------------------
        juce::StringArray names;
        for (const auto& entry : factory) names.add (entry.name);
        if (names.isEmpty())
            return done (false, "There are no factory sounds to start from.");

        ModelRequest q;
        q.messages.push_back ({ "system", system });
        q.messages.push_back ({ "user", "A musician asks for a new sound: \"" + request + "\"\n\n"
                                        "Which factory sound is the best starting point? Pick one that is already close in character, "
                                        "so that few settings need to change. Pick \"Init\" (a single plain oscillator, no filter, no "
                                        "effects) only if nothing is close.\n"
                                        "Reply as {\"start\": \"<name>\"}." });
        q.grammar = choiceGrammar (names);
        q.maxTokens = 60;
        q.temperature = 0.2;

        const ModelReply reply = model.complete (q, [&progress] (const juce::String& text) { if (progress) progress ("start", text); });
        count (turn, reply);
        if (! reply.ok)
            return done (false, reply.error);

        const CatalogEntry* entry = find (parseChoice (reply.text));
        if (entry == nullptr) entry = find ("Init");
        if (entry == nullptr) entry = &factory.front();
        turn.startedFrom = entry->name;
        working = entry->sound;
        heardNow = listen ? listen (working) : Heard();
    }
    else
    {
        working = *current;
    }

    // ---- write the changes, check them, repair if needed --------------------------------------
    juce::StringArray problems;
    for (int attempt = 0; attempt <= kMaxRepairs; ++attempt)
    {
        juce::String ask;
        if (attempt > 0)
        {
            ask << "The sound you just made has these problems:\n";
            for (const auto& p : problems) ask << "- " << p << "\n";
            ask << "Fix exactly these and change nothing else. Keep its name.";
        }
        else if (fresh)
        {
            ask << "A musician asks for a new sound: \"" << request << "\"\n"
                << "You chose the factory sound \"" << turn.startedFrom << "\" as the starting point. Turn it into the sound they asked "
                   "for: change what is needed, and give it a new name and notes of its own.";
        }
        else
        {
            ask << "The musician asks: \"" << request << "\"";
        }

        ask << "\n\nThe current sound:\n" << describe (working);
        if (heardNow.played)
            ask << "measured when played: " << heardNow.asText() << "\n";
        if (! requests.isEmpty())
        {
            ask << "\nWhat the musician asked for earlier in this conversation, oldest first:\n";
            for (const auto& r : requests) ask << "- " << r << "\n";
            if (attempt > 0) ask << "- " << request << "\n";
        }
        else if (attempt > 0)
        {
            ask << "\nThe musician's request was: \"" << request << "\"\n";
        }

        ModelRequest q;
        q.messages.push_back ({ "system", system });
        q.messages.push_back ({ "user", ask });
        q.grammar = grammar;
        q.maxTokens = 2400;
        q.temperature = attempt > 0 ? 0.3 : 0.7;

        const char* stage = attempt > 0 ? "repair" : "write";
        const ModelReply reply = model.complete (q, [&progress, stage] (const juce::String& text) { if (progress) progress (stage, text); });
        count (turn, reply);
        if (! reply.ok)
            return done (false, reply.error);

        Sound candidate = working;
        ApplyReport report;
        juce::String applyError;
        if (reply.cutOff || ! applyReply (reply.text, candidate, report, applyError))
        {
            problems.clear();
            problems.add (reply.cutOff ? "your reply was too long and was cut off before it ended; change fewer settings"
                                       : "your reply could not be read: " + applyError);
            if (attempt == kMaxRepairs)
                return done (false, "The model's reply could not be used: " + problems[0]);
            turn.repairs = attempt + 1;
            turn.repaired.addArray (problems);
            continue;
        }

        if (attempt == 0)
        {
            turn.report = report;
        }
        else
        {
            for (const auto& c : report.changes) turn.report.changes.add ("(repair) " + c);
            for (const auto& d : report.dropped) turn.report.dropped.add ("(repair) " + d);
        }

        working = candidate;
        problems = bankRuleProblems (working.patch, working.values);
        problems.addArray (designProblems (working.patch, working.values));
        if (listen)
        {
            heardNow = listen (working);
            if (! heardNow.played || ! heardNow.finite || heardNow.silent)
                problems.add (heardNow.asText());
        }

        if (problems.isEmpty() || attempt == kMaxRepairs)
            break;
        turn.repairs = attempt + 1;
        turn.repaired.addArray (problems);
    }

    // ---- keep it -------------------------------------------------------------------------
    if (current.has_value())
        undoSteps.push_back ({ *current, lastHeard, requests });
    current = working;
    lastHeard = heardNow;
    requests.add (request);

    turn.problems = problems;
    turn.heard = heardNow;
    return done (true);
}

} // namespace cnoidal::assist
