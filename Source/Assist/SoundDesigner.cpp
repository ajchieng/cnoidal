// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "SoundDesigner.h"

#include <map>
#include <set>

#include "SoundCheck.h"

namespace cnoidal::assist
{

juce::String Heard::asText() const
{
    if (! played)  return "it could not be loaded";
    if (! finite)  return "its output is not a valid signal";
    if (silent)    return "it is silent when a key is played";

    // In the reply's own terms, so that an aim can be set against it figure for figure.
    juce::String t;
    t << "attack_ms " << juce::roundToInt (speakMs) << " (until a held note reaches half its loudest level); "
      << "held_db " << juce::roundToInt (heldDb) << " (its level after " << juce::roundToInt (heldSeconds) << " s under the key, against its loudest moment); "
      << "tail_s " << (tailSeconds >= 14.9 ? juce::String ("more than 15") : juce::String (tailSeconds, 1)) << " (ringing after the key is let go, echoes and reverb included); "
      << "bright_hz " << juce::roundToInt (centreHz) << " (the centre of its spectrum: " << juce::roundToInt (startHz) << " as the note starts, "
      << juce::roundToInt (endHz) << " as the key is let go); ";
    if (clarity >= 0.5)
        t << "it is " << juce::String (std::abs (pitchOffset), 2) << " semitones " << (pitchOffset >= 0.0 ? "above" : "below") << " the key played";
    else
        t << "it has no clear pitch";
    return t;
}

// =============================================================================================
std::vector<Miss> aimMisses (const Aim& aim, const Heard& before, const Heard& after, const Sound& sound)
{
    using namespace cno;
    std::vector<Miss> misses;
    if (! aim.given || ! after.played || ! after.finite || after.silent)
        return misses;

    const auto& v = sound.values;
    const auto num = [] (double x)
    {
        const juce::String t = juce::String (x, 3).trimCharactersAtEnd ("0").trimCharactersAtEnd (".");
        return t.isEmpty() || t == "-" ? juce::String ("0") : t;
    };
    const auto ms = [] (double x) { return juce::String (juce::roundToInt (x)) + " ms"; };
    const auto secs = [] (double x) { return juce::String (x, 1) + " s"; };
    const auto hz = [] (double x) { return juce::String (juce::roundToInt (x)) + " Hz"; };
    const auto setting = [&v, &num] (int param) { return juce::String (paramInfo (param).id) + " is " + num (v[param]); };
    const juce::String held = juce::String (juce::roundToInt (after.heldSeconds)) + " s";

    // ---- how it starts ------------------------------------------------------------------------
    {
        const double a = aim.attackMs, m = after.speakMs, whole = after.heldSeconds * 1000.0;
        const bool pastMeasuring = a > 0.5 * whole && m > 0.35 * whole;      // both slower than one held note can show
        const juce::String figures = "attack_ms measures " + juce::String (juce::roundToInt (m)) + ", the aim was " + juce::String (juce::roundToInt (a)) + ". "
                                   + setting (envParam (0, EnvP::Attack)) + " and " + setting (envParam (0, EnvP::Delay));
        if (! pastMeasuring && m > 3.0 * a && m - a > 40.0)
            misses.push_back ({ "starts more slowly than aimed for (" + ms (m) + ", aim " + ms (a) + ")",
                                figures + ". An envelope or LFO with a slow start that is routed to a level or a cutoff holds the start back too." });
        else if (! pastMeasuring && a > 3.0 * m && a - m > 40.0)
            misses.push_back ({ "starts faster than aimed for (" + ms (m) + ", aim " + ms (a) + ")",
                                figures + ". The fade-in is env1_attack; a negative env1_atk_curve makes it rise early." });
    }

    // ---- whether it holds under the key ---------------------------------------------------------
    if (v[pid::ArpOn] < 0.5f)
    {
        const double a = aim.heldDb, m = after.heldDb;
        const juce::String figures = "held_db measures " + juce::String (juce::roundToInt (m)) + " after " + held + " under the key, the aim was " + juce::String (juce::roundToInt (a)) + ". "
                                   + setting (envParam (0, EnvP::Sustain)) + " and " + setting (envParam (0, EnvP::Decay));
        if (a >= -8.0 && m <= -18.0)
            misses.push_back ({ "dies away under the key where it was meant to hold (" + juce::String (juce::roundToInt (m)) + " dB after " + held + ")",
                                figures + ". A note that holds needs env1_sustain 0.7 to 1; a route that closes a filter or lowers a level as the note goes on has the same effect." });
        else if (a <= -18.0 && m >= -3.0)       // (a bell that is 6 dB down after a second is dying away, only slowly)
            misses.push_back ({ "holds under the key where it was meant to die away (" + juce::String (juce::roundToInt (m)) + " dB after " + held + ")",
                                figures + ". A note that dies away needs env1_sustain 0 and an env1_decay well under " + held + "." });
    }

    // ---- how long it rings ----------------------------------------------------------------------
    {
        const double a = aim.tailSeconds, m = after.tailSeconds;
        juce::String figures = "tail_s measures " + num (m) + ", the aim was " + num (a) + ". " + setting (envParam (0, EnvP::Release));
        figures << (v[pid::DelayOn] > 0.5f ? "; the delay is on (" + setting (pid::DelayFb) + ", " + setting (pid::DelayMix) + ")" : juce::String ("; the delay is off"))
                << (v[pid::ReverbOn] > 0.5f ? "; the reverb is on (" + setting (pid::ReverbDecay) + ", " + setting (pid::ReverbMix) + ")" : juce::String ("; the reverb is off"))
                << ". All three ring on after the key is let go.";
        // A tail that was to change clearly from the one before (by half as much again, or to two
        // thirds) and has gone less than half the way there, counted as ratios: the listening of
        // 30 December found such changes too small to hear ("less reverb" from 5.9 to 3.7 s).
        // Both notes must still sound as the key is let go, or there is no tail to compare. An aim
        // under 0.3 s counts as 0.3 s, which the reference calls tight and dry already: aimed at 0
        // ("dry", "no tail"), every tail at all would be "only a little less" than wanted.
        const double b = before.tailSeconds;
        const bool compares = before.played && ! before.silent && b > 0.05 && b < 14.9 && m < 14.9 && before.heldDb > -20.0 && after.heldDb > -20.0;
        const double dry = juce::jmax (a, 0.3);
        const double wanted = compares ? dry / b : 1.0, got = compares ? m / b : 1.0;
        const juce::String change = "(" + secs (m) + ", was " + secs (b) + ", aim " + secs (a) + ")";

        if (m > 2.5 * a && m - a > 0.4)
            misses.push_back ({ "rings longer after the key than aimed for (" + secs (m) + ", aim " + secs (a) + ")", figures });
        else if (a > 2.5 * m && a - m > 0.4 && m < 14.9 && after.heldDb > -20.0)
            misses.push_back ({ "stops sooner after the key than aimed for (" + secs (m) + ", aim " + secs (a) + ")", figures });
        else if (wanted >= 1.5 && dry - b > 0.3 && got < std::sqrt (wanted))
            misses.push_back ({ "rings on only a little longer than before " + change, figures + " A longer tail has to be heard at once: at least double what makes it." });
        else if (wanted <= 1.0 / 1.5 && b - dry > 0.3 && got > std::sqrt (wanted))
            misses.push_back ({ "rings on only a little less than before " + change, figures + " A shorter tail has to be heard at once: at least halve what makes it, or switch it off." });
    }

    // ---- how bright it is -----------------------------------------------------------------------
    // Only the direction that was asked for is held to account: a sound that was to get brighter
    // and did not. Getting brighter than meant, or brighter when nothing was said, is left alone:
    // distortion, noise and a shorter note all move the figure as a side effect of what was asked.
    // The note's start counts as well as the whole of it, because a change to how long the note
    // lasts changes how much of its darker end is in the average. Two notes on different keys do
    // not compare: a sound that became a bass is played two octaves lower.
    if (aim.brighter != 0 && before.played && ! before.silent && before.centreHz > 0.0 && after.centreHz > 0.0 && before.root == after.root)
    {
        const double m = after.centreHz, b = before.centreHz;
        const double whole = m / b, start = before.startHz > 0.0 && after.startHz > 0.0 ? after.startHz / before.startHz : whole;
        const double most = juce::jmax (whole, start), least = juce::jmin (whole, start);
        const juce::String step = brightnessSteps()[juce::jlimit (0, 4, aim.brighter + 2)];
        juce::String figures = "bright_hz measures " + juce::String (juce::roundToInt (m)) + ", it was " + juce::String (juce::roundToInt (b))
                             + " before your change and the aim was \"" + step + "\".";
        for (int f = 0; f < kNumFilters; ++f)
            figures << (v[filterParam (f, FltP::On)] > 0.5f ? " " + setting (filterParam (f, FltP::Cutoff)) + "." : " Filter " + juce::String (f + 1) + " is off.");
        figures << " A cutoff has to move by an octave or more to be heard, and every route into it counts; the wave an oscillator plays sets how bright it can be.";
        const juce::String change = "(" + hz (m) + ", was " + hz (b) + ")";

        // A step has to be heard: a third of an octave at least, two thirds for "much" (the sizes
        // the ASK bench holds its "brighter" and "darker" to since the listening of 30 December,
        // which every result the listener called good still met).
        constexpr double third = 1.2599, twoThirds = 1.5874;
        if (aim.brighter > 0 && most < 1.12)
            misses.push_back ({ "is no brighter than before " + change, figures });
        else if (aim.brighter > 0 && most < (aim.brighter == 2 ? twoThirds : third))
            misses.push_back ({ "is only a little brighter than before " + change, figures });
        else if (aim.brighter < 0 && least > 0.9)
            misses.push_back ({ "is no darker than before " + change, figures });
        else if (aim.brighter < 0 && least > (aim.brighter == -2 ? 1.0 / twoThirds : 1.0 / third))
            misses.push_back ({ "is only a little darker than before " + change, figures });
    }

    return misses;
}

// =============================================================================================
SoundDesigner::SoundDesigner (ModelClient& m, std::vector<CatalogEntry> factorySounds, Listener listener)
    : model (m), factory (std::move (factorySounds)), listen (std::move (listener)), grammar (replyGrammar (true)), changeGrammar (replyGrammar (false))
{
    // The fixed part of every request: the reference. It never changes, so a model server reads it
    // once and keeps it. The factory sounds a request may start from go with the request itself
    // (see shortlist).
    system = referenceText();
}

namespace
{
    // A text's words for matching: lower case, letters and digits only, a plural's "s" taken off,
    // and the words that say nothing about a sound left out.
    juce::StringArray matchWords (const juce::String& text)
    {
        static const juce::StringArray empty { "a", "an", "and", "the", "of", "with", "for", "to", "in", "on", "that", "is", "it", "its", "like",
                                               "some", "very", "more", "less", "sound", "sounds", "synth", "patch", "preset", "make", "me", "my",
                                               "i", "want", "need", "something", "kind", "sort", "really", "bit", "little", "but", "not", "no",
                                               "this", "be", "as", "at", "by", "or", "from", "into", "up", "down", "m1", "m2", "m3", "m4", "plays",
                                               "play", "adds", "add", "sets", "set", "one", "two" };
        juce::StringArray words;
        juce::String word;
        const auto flush = [&]
        {
            if (word.length() > 3 && word.endsWithChar ('s') && ! word.endsWith ("ss"))
                word = word.dropLastCharacters (1);
            if (word.isNotEmpty() && ! empty.contains (word))
                words.addIfNotAlreadyThere (word);
            word.clear();
        };
        const juce::String lower = text.toLowerCase();
        for (auto p = lower.getCharPointer(); ! p.isEmpty();)
        {
            const juce::juce_wchar c = p.getAndAdvance();
            if (juce::CharacterFunctions::isLetterOrDigit (c)) word += c;
            else flush();
        }
        flush();
        return words;
    }

    // Words a musician uses for a category, beside its own name.
    juce::String categoryFor (const juce::String& word)
    {
        static const std::map<juce::String, juce::String> said {
            { "piano", "keys" }, { "organ", "keys" }, { "ep", "keys" }, { "key", "keys" }, { "violin", "strings" }, { "cello", "strings" },
            { "string", "strings" }, { "orchestra", "strings" }, { "orchestral", "strings" }, { "horn", "brass" }, { "trumpet", "brass" },
            { "drum", "drums" }, { "kick", "drums" }, { "snare", "drums" }, { "hat", "drums" }, { "percussion", "drums" },
            { "choir", "vocal" }, { "voice", "vocal" }, { "vox", "vocal" }, { "riser", "fx" }, { "sweep", "fx" }, { "impact", "cinematic" },
            { "arpeggio", "arp" }, { "arpeggiated", "arp" }, { "drone", "texture" }, { "atmosphere", "texture" }, { "ambience", "texture" },
            { "bell", "bells" }, { "mallet", "bells" }, { "sequence", "sequence" }, { "sequenced", "sequence" }, { "chord", "chords" },
            { "stab", "chords" }, { "sub", "bass" }, { "808", "bass" } };
        const auto it = said.find (word);
        return it != said.end() ? it->second : word;
    }
}

std::vector<const CatalogEntry*> SoundDesigner::shortlist (const juce::String& request) const
{
    const juce::StringArray asked = matchWords (request);
    // The category each asked word names, in the form a category's name is matched in ("keys" is
    // matched as "key"), so that "piano" finds Keys and "kick" Drums.
    juce::StringArray said;
    for (const auto& w : asked)
    {
        const auto words = matchWords (categoryFor (w));
        said.add (words.isEmpty() ? w : words[0]);
    }
    std::vector<std::pair<int, size_t>> scored;           // score, place in the bank
    for (size_t i = 0; i < factory.size(); ++i)
    {
        const auto& e = factory[i];
        if (leaveOut.contains (e.name))
            continue;
        const auto name = matchWords (e.name), notes = matchWords (e.notes), pack = matchWords (e.pack);
        const auto category = matchWords (e.category);
        juce::StringArray tags;
        for (const auto& t : e.tags)
            tags.addArray (matchWords (t.replaceCharacter ('-', ' ') + " " + t.removeCharacters ("-")));
        int score = 0;
        for (int k = 0; k < asked.size(); ++k)
        {
            const auto& w = asked[k];
            if (name.contains (w))                                                              score += 4;
            if (category.contains (w) || category.contains (said[k]))                           score += 3;
            if (tags.contains (w))                                                              score += 2;
            if (notes.contains (w))                                                             score += 1;
            if (pack.contains (w))                                                              score += 1;
        }
        scored.emplace_back (score, i);
    }
    std::stable_sort (scored.begin(), scored.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });

    std::vector<const CatalogEntry*> chosen;
    std::set<size_t> taken;
    for (const auto& [score, i] : scored)
    {
        if (score <= 0 || (int) chosen.size() >= kShortlist) break;
        chosen.push_back (&factory[i]);
        taken.insert (i);
    }

    // the places left: one sound of each category in turn, in the bank's order
    for (bool added = true; added && (int) chosen.size() < kShortlist;)
    {
        added = false;
        std::set<juce::String> thisRound;
        for (size_t i = 0; i < factory.size() && (int) chosen.size() < kShortlist; ++i)
            if (taken.count (i) == 0 && ! leaveOut.contains (factory[i].name) && thisRound.insert (factory[i].category).second)
            {
                chosen.push_back (&factory[i]);
                taken.insert (i);
                added = true;
            }
    }

    if (const auto* init = find ("Init"); init != nullptr && std::find (chosen.begin(), chosen.end(), init) == chosen.end())
        chosen.push_back (init);
    return chosen;
}

const CatalogEntry* SoundDesigner::find (const juce::String& name) const
{
    if (leaveOut.contains (name))
        return nullptr;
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
    if (lastHeard.stopped) lastHeard = {};          // (called off: the next request listens again)
}

void SoundDesigner::startFrom (const Sound& sound, const juce::StringArray& earlier)
{
    const bool held = current.has_value() && lastHeard.played
                   && juce::JSON::toString (current->toVar(), true) == juce::JSON::toString (sound.toVar(), true);
    const Heard known = lastHeard;
    startNew();
    current = sound;
    requests = earlier;
    if (requests.size() > kMaxEarlier)
        requests.removeRange (0, requests.size() - kMaxEarlier);
    if (held)
        lastHeard = known;
    else if (listen)
        lastHeard = listen (*current);
    if (lastHeard.stopped) lastHeard = {};          // a listen that was called off says nothing about the sound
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

namespace
{
    const char* const kWarmUp = "Reply with the single word: ready";
}

ModelReply SoundDesigner::warmUp()
{
    ModelRequest q;
    q.messages.push_back ({ "system", system });
    q.messages.push_back ({ "user", kWarmUp });
    q.maxTokens = 4;
    q.temperature = 0.0;
    return model.complete (q);
}

juce::String SoundDesigner::warmUpText() const
{
    return system + "\n" + kWarmUp;
}

// =============================================================================================
Turn SoundDesigner::ask (const juce::String& request, const Progress& progress, const Started& startedWith)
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

    // What is left of the request's time, for the next call to the model; 0 once it has run out.
    const double limitMs = timeLimitSeconds * 1000.0;
    const auto timeLeft = [started, limitMs] { return juce::jmax (0, (int) (limitMs - (juce::Time::getMillisecondCounterHiRes() - started))); };
    const int limitSeconds = juce::jmax (1, juce::roundToInt (timeLimitSeconds));
    const juce::String limitText = limitSeconds < 120 ? juce::String (limitSeconds) + (limitSeconds == 1 ? " second" : " seconds")
                                                      : juce::String (juce::roundToInt (limitSeconds / 60.0)) + " minutes";
    const juce::String tooLong = "The request took longer than " + limitText + ", so it was given up on. The sound in the synth was left as it is.";

    Sound working;
    Heard heardNow = lastHeard;
    const bool fresh = ! current.has_value();

    if (fresh)
    {
        // ---- which factory sound to begin from ------------------------------------------------
        const auto candidates = shortlist (request);
        juce::StringArray names;
        juce::String listed;
        for (const auto* entry : candidates)
        {
            names.add (entry->name);
            listed << "  " << entry->name << " (" << entry->category << "): " << entry->notes << "\n";
        }
        if (names.isEmpty())
            return done (false, "There are no factory sounds to start from.");

        ModelRequest q;
        q.messages.push_back ({ "system", system });
        q.messages.push_back ({ "user", "A musician asks for a new sound: \"" + request + "\"\n\n"
                                        "FACTORY SOUNDS that could be a starting point, as name (category): description\n" + listed + "\n"
                                        "Which of these factory sounds is the best starting point? Pick one that is already close in character, "
                                        "so that few settings need to change. Pick \"Init\" (a single plain oscillator, no filter, no "
                                        "effects) only if nothing is close.\n"
                                        "Reply as {\"start\": \"<name>\"}." });
        q.grammar = choiceGrammar (names);
        q.maxTokens = 60;
        q.temperature = 0.2;
        q.seed = seed;
        q.timeLimitMs = timeLeft();
        if (q.timeLimitMs <= 0)
            return done (false, tooLong);

        if (progress) progress ("start", {});
        const ModelReply reply = model.complete (q, [&progress] (const juce::String& text) { if (progress) progress ("start", text); });
        count (turn, reply);
        if (! reply.ok)
        {
            turn.cancelled = reply.cancelled;
            return done (false, reply.timedOut && timeLeft() <= 0 ? tooLong : reply.error);
        }

        const CatalogEntry* entry = find (parseChoice (reply.text));
        if (entry == nullptr) entry = find ("Init");
        if (entry == nullptr) entry = &factory.front();
        turn.startedFrom = entry->name;
        working = entry->sound;
        working.patch.pack.clear();                 // the new sound is not in the factory's pack, and its tags were the old sound's
        working.patch.tags.clear();
        if (startedWith) startedWith (working);
        heardNow = listen ? listen (working) : Heard();
        if (heardNow.stopped)
        {
            turn.cancelled = true;
            return done (false, "Cancelled.");
        }
    }
    else
    {
        working = *current;
    }
    const Sound began = working;
    const Heard heardBefore = heardNow;

    // ---- write the changes, check them, repair if needed --------------------------------------
    juce::StringArray problems;                 // what the next attempt is asked to put right
    juce::StringArray rulesBroken;
    int aimRepairs = 0;
    bool haveFirst = false;                     // an answer that could be read has come in
    for (int attempt = 0; attempt <= kMaxRepairs; ++attempt)
    {
        juce::String ask;
        if (attempt > 0)
        {
            ask << "The sound you just made has these problems:\n";
            for (const auto& p : problems) ask << "- " << p << "\n";
            ask << "Fix exactly these and change nothing else. Repeat the aim you gave, and leave out the name, category and notes unless they are what is wrong.";
        }
        else if (fresh)
        {
            ask << "A musician asks for a new sound: \"" << request << "\"\n"
                << "You chose the factory sound \"" << turn.startedFrom << "\" as the starting point because it is close. Decide what the "
                   "sound they asked for should measure as (the aim). Then make every quality the request names unmistakable in the "
                   "result, changing the settings that produce it by as much as that takes, and leave alone the parts of the starting "
                   "sound that the request says nothing about. A starting sound that already is what they asked for needs very little. "
                   "Something it came with that works against the request has to go: a reverb or delay on a sound asked to be dry or "
                   "short, movement on one asked to be still. Give it a new name and notes of its own.";
        }
        else
        {
            ask << "The musician asks for a change to the current sound: \"" << request << "\"\n"
                << "Do what was asked, by enough that someone who is not listening for it hears it at once (see CHANGES THAT ARE "
                   "HEARD), and leave the rest of the sound as it is.";
        }

        ask << "\n\nThe current sound, for reference. Do not copy any of it into your reply: a reply lists only what you change, "
               "and every setting, wavetable, LFO shape, route and macro name you leave out stays exactly as it is here.\n" << describe (working);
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
        q.grammar = fresh && ! haveFirst ? grammar : changeGrammar;       // a new sound has to be named, once
        q.maxTokens = 2400;
        q.temperature = attempt > 0 ? 0.3 : 0.7;
        q.seed = seed;
        q.timeLimitMs = timeLeft();
        if (q.timeLimitMs <= 0)
            return done (false, tooLong);

        const char* stage = attempt > 0 ? "repair" : "write";
        if (progress) progress (stage, {});
        const ModelReply reply = model.complete (q, [&progress, stage] (const juce::String& text) { if (progress) progress (stage, text); });
        count (turn, reply);
        if (! reply.ok)
        {
            turn.cancelled = reply.cancelled;
            return done (false, reply.timedOut && timeLeft() <= 0 ? tooLong : reply.error);
        }
        turn.replies.add (reply.text);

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

        // routes that the change has left with nothing to move go without asking
        report.changes.addArray (dropLeftoverRoutes (candidate.patch, candidate.values, working.patch.matrix));

        if (! haveFirst)
        {
            haveFirst = true;
            turn.report = report;
            turn.aim = report.aim;                          // a repair is held to the first aim, not to one it restates
        }
        else
        {
            for (const auto& c : report.changes) turn.report.changes.add ("(repair) " + c);
            for (const auto& d : report.dropped) turn.report.dropped.add ("(repair) " + d);
        }

        working = candidate;
        rulesBroken = bankRuleProblems (working.patch, working.values);
        rulesBroken.addArray (designProblems (working.patch, working.values));
        // (with what the musician typed, now and earlier about this sound: a name they chose is theirs)
        rulesBroken.addArray (nameProblems (working.patch, working.values, fresh ? nullptr : &began.patch, fresh ? nullptr : &began.values,
                                            requests.joinIntoString ("\n") + "\n" + request));
        std::vector<Miss> misses;
        if (listen)
        {
            heardNow = listen (working);
            if (heardNow.stopped)
            {
                // CANCEL while it was played: nothing is kept, as when the model's reply is cancelled
                turn.cancelled = true;
                return done (false, "Cancelled.");
            }
            if (! heardNow.played || ! heardNow.finite || heardNow.silent)
                rulesBroken.add (heardNow.asText());
            else
                misses = aimMisses (turn.aim, heardBefore, heardNow, working);
        }
        turn.missed.clear();
        for (const auto& m : misses) turn.missed.add (m.what);

        // a miss is sent back once: a second answer that still misses is not likely to be put
        // right by a third, and each one is a long wait
        const bool sendMisses = ! misses.empty() && aimRepairs < kMaxAimRepairs;
        if ((rulesBroken.isEmpty() && ! sendMisses) || attempt == kMaxRepairs)
            break;

        problems = rulesBroken;
        turn.repaired.addArray (rulesBroken);
        if (sendMisses)
        {
            ++aimRepairs;
            for (const auto& m : misses)
            {
                problems.add ("it " + m.what + ". " + m.how);
                turn.repaired.add ("it " + m.what);
            }
        }
        turn.repairs = attempt + 1;
    }

    // A sound that could not be played, or plays as silence, is not a result. Nothing is kept:
    // the conversation stays where it was, and so does the synth of whoever asked.
    if (listen && (! heardNow.played || ! heardNow.finite || heardNow.silent))
    {
        turn.problems = rulesBroken;
        turn.heard = heardNow;
        return done (false, juce::String ("The model's sound was not loaded: ") + heardNow.asText() + ", and "
                                + (turn.repairs == 1 ? juce::String ("one correction") : juce::String (turn.repairs) + " corrections")
                                + " did not put that right. The sound in the synth was left as it is.");
    }

    // ---- keep it -------------------------------------------------------------------------
    if (current.has_value())
        undoSteps.push_back ({ *current, lastHeard, requests });
    current = working;
    lastHeard = heardNow;
    requests.add (request);
    if (requests.size() > kMaxEarlier)                  // a long conversation must not outgrow what the model can read
        requests.removeRange (0, requests.size() - kMaxEarlier);

    turn.problems = rulesBroken;
    turn.heard = heardNow;
    turn.changes = differences (began, working);
    return done (true);
}

} // namespace cnoidal::assist
