// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "SoundDesigner.h"
#include "SoundSearch.h"
#include "Synonyms.h"

#include <array>
#include <map>
#include <set>

#include "Audition.h"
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
        // Asked for: by half as much again, or to two thirds; where there was no tail after the key
        // at all, a tail of a second or more (an aim of half a second there may only be loose).
        const bool longer = b > 0.05 ? dry / b >= 1.5 && dry - b > 0.3 : dry >= 1.0;
        const bool shorter = b > 0.05 && dry / b <= 1.0 / 1.5 && b - dry > 0.3;

        // A note that has died away under the key both times has little or no tail after the key
        // to compare ("more reverb" on a music box that left the reverb switched off measured 0 s
        // after the key both times, and was let through): how long it rings from the strike is
        // compared instead, and the change the aim asks of the tail is asked of that.
        const bool fromStrike = ! compares && before.played && ! before.silent && before.heldDb <= -20.0 && after.heldDb <= -20.0
                                && before.ringSeconds > 0.05 && m < 14.9;
        const double from = fromStrike ? before.ringSeconds : b;
        const double wanted = compares ? dry / b : (fromStrike ? (from + dry - b) / from : 1.0);
        const double got = compares ? m / b : (fromStrike ? after.ringSeconds / from : 1.0);
        const juce::String change = fromStrike ? "(it dies away under the key, and rings " + secs (after.ringSeconds) + " from the strike, was " + secs (from) + ")"
                                               : "(" + secs (m) + ", was " + secs (b) + ", aim " + secs (a) + ")";
        const juce::String why = fromStrike ? " A note that dies away under the key rings on through what comes after it: the reverb, the delay and env1_decay." : juce::String();

        if (m > 2.5 * a && m - a > 0.4)
            misses.push_back ({ "rings longer after the key than aimed for (" + secs (m) + ", aim " + secs (a) + ")", figures });
        else if (a > 2.5 * m && a - m > 0.4 && m < 14.9 && after.heldDb > -20.0)
            misses.push_back ({ "stops sooner after the key than aimed for (" + secs (m) + ", aim " + secs (a) + ")", figures });
        else if ((compares || fromStrike) && longer && got < std::sqrt (wanted))
            misses.push_back ({ "rings on only a little longer than before " + change,
                                figures + why + " A longer tail has to be heard at once: at least double what makes it, and switch on what is off." });
        else if ((compares || fromStrike) && shorter && got > std::sqrt (wanted))
            misses.push_back ({ "rings on only a little less than before " + change,
                                figures + why + " A shorter tail has to be heard at once: at least halve what makes it, or switch it off." });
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
    for (const auto& e : factory)
        for (const auto& w : matchWords (e.category))
            categoryWords.addIfNotAlreadyThere (w);
}

std::vector<const CatalogEntry*> SoundDesigner::shortlist (const juce::String& request) const
{
    std::vector<const CatalogEntry*> chosen;
    for (const auto& l : listed (request))
        chosen.push_back (l.entry);
    return chosen;
}

std::vector<SoundDesigner::Listed> SoundDesigner::listed (const juce::String& request, int most) const
{
    // The request's own words (less those it turns around: "reverb" in "no reverb"), and the
    // bank's words it reaches through the synonym table, grouped by the word or phrase they came from.
    const juce::StringArray asked = SynonymTable::askedWords (request);
    std::vector<std::vector<SynonymTable::Expansion>> reached;
    std::set<size_t> categoryLines;         // the table's lines that name only categories ("piano = keys")
    if (synonyms != nullptr)
    {
        for (auto& e : synonyms->expand (request))
        {
            if (reached.empty() || reached.back().front().from != e.from) reached.emplace_back();
            reached.back().push_back (std::move (e));
        }
        for (const auto& group : reached)
        {
            bool only = true;
            for (const auto& w : synonyms->groups()[group.front().group].means)
                only = only && matchWords (w).size() == 1 && categoryWords.contains (matchWords (w)[0]);
            if (only) categoryLines.insert (group.front().group);
        }
    }

    // A sound's score from its words and from synonyms, and with `why` where each was found. A word
    // of the request counts in every field it is in; through synonyms it counts half as much, once,
    // in the best field any of its synonyms reaches, and not at all where it was found itself. A
    // line of the table that names only categories ("piano = keys") stands for those categories:
    // it counts as much as the category's own name would, in the category alone.
    struct Score { int words = 0, synonyms = 0; };
    const auto scoreOf = [&asked, &reached, &categoryLines] (const CatalogEntry& e, juce::StringArray* why)
    {
        const auto name = matchWords (e.name), notes = matchWords (e.notes), pack = matchWords (e.pack);
        const auto category = matchWords (e.category);
        juce::StringArray tags;
        for (const auto& t : e.tags)
            tags.addArray (matchWords (t.replaceCharacter ('-', ' ') + " " + t.removeCharacters ("-")));
        const std::array<const juce::StringArray*, 5> fields { &name, &category, &tags, &notes, &pack };
        static constexpr std::array<int, 5> points { 8, 6, 4, 2, 2 };
        static constexpr std::array<const char*, 5> fieldName { "name", "category", "tags", "notes", "pack" };

        Score score;
        juce::StringArray found;                // the asked words this sound has
        for (const auto& w : asked)
        {
            juce::StringArray where;
            for (size_t f = 0; f < fields.size(); ++f)
                if (fields[f]->contains (w))
                {
                    score.words += points[f];
                    where.add (juce::String (fieldName[f]) + " +" + juce::String (points[f]));
                }
            if (! where.isEmpty())
            {
                found.add (w);
                if (why != nullptr) why->add (w + ": " + where.joinIntoString (", "));
            }
        }
        for (const auto& group : reached)
        {
            const auto& fromWords = group.front().fromWords;
            if (categoryLines.count (group.front().group) == 1)
            {
                bool itself = false;
                for (const auto& w : fromWords) itself = itself || category.contains (w);
                for (const auto& x : group)
                    if (! itself && x.parts.size() == 1 && category.contains (x.parts[0]))
                    {
                        score.synonyms += points[1];
                        if (why != nullptr) why->add (x.from + " -> " + x.word + ": category +" + juce::String (points[1]));
                        break;
                    }
                continue;
            }
            bool itself = ! fromWords.isEmpty();
            for (const auto& w : fromWords) itself = itself && found.contains (w);
            if (itself) continue;
            int best = 0;
            juce::String bestText;
            for (const auto& x : group)
                for (size_t f = 0; f < fields.size(); ++f)
                {
                    bool has = ! x.parts.isEmpty();
                    for (const auto& part : x.parts) has = has && fields[f]->contains (part);
                    has = has || (x.joined.isNotEmpty() && fields[f]->contains (x.joined));
                    if (has && points[f] / 2 > best)
                    {
                        best = points[f] / 2;
                        bestText = x.from + " -> " + x.word + ": " + fieldName[f] + " +" + juce::String (best);
                    }
                }
            score.synonyms += best;
            if (why != nullptr && best > 0) why->add (bestText);
        }
        return score;
    };

    std::vector<std::pair<int, size_t>> scored;           // score, place in the bank
    for (size_t i = 0; i < factory.size(); ++i)
        if (! leaveOut.contains (factory[i].name))
        {
            const Score sc = scoreOf (factory[i], nullptr);
            scored.emplace_back (sc.words + sc.synonyms, i);
        }
    std::stable_sort (scored.begin(), scored.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });

    std::vector<Listed> chosen;
    std::set<size_t> taken;
    for (const auto& [score, i] : scored)
    {
        if (score <= 0 || (int) chosen.size() >= most) break;
        Listed l;
        l.entry = &factory[i];
        const Score sc = scoreOf (factory[i], &l.why);
        l.words = sc.words;
        l.synonyms = sc.synonyms;
        chosen.push_back (l);
        taken.insert (i);
    }

    // the places left: one sound of each category in turn, in the bank's order
    for (bool added = true; added && (int) chosen.size() < most;)
    {
        added = false;
        std::set<juce::String> thisRound;
        for (size_t i = 0; i < factory.size() && (int) chosen.size() < most; ++i)
            if (taken.count (i) == 0 && ! leaveOut.contains (factory[i].name) && thisRound.insert (factory[i].category).second)
            {
                chosen.push_back ({ &factory[i], 0, 0, {} });
                taken.insert (i);
                added = true;
            }
    }

    if (const auto* init = find ("Init"); init != nullptr
        && std::none_of (chosen.begin(), chosen.end(), [init] (const Listed& l) { return l.entry == init; }))
    {
        Listed l;
        l.entry = init;
        const Score sc = scoreOf (*init, &l.why);   // always listed, whatever it scores
        l.words = sc.words;
        l.synonyms = sc.synonyms;
        chosen.push_back (l);
    }
    return chosen;
}

void SoundDesigner::useSoundMap (std::shared_ptr<const SoundMap> map)
{
    soundMap = std::move (map);
    soundVectors.assign (factory.size(), nullptr);
    if (soundMap != nullptr)
        for (size_t i = 0; i < factory.size(); ++i)
            soundVectors[i] = soundMap->soundVector (factory[i].name, soundFingerprint (factory[i].sound));
}

SoundDesigner::Blend SoundDesigner::blend (const juce::String& request) const
{
    Blend b;
    std::vector<float> heard;
    if (soundMap != nullptr && hearRequest)
        heard = hearRequest (request);
    if (soundMap == nullptr || (int) heard.size() != soundMap->width())
    {
        b.offered = shortlist (request);                                // words alone, as before
        return b;
    }
    b.bySound = true;

    // the pool: the types the request names, or every sound ASK can begin from
    juce::StringArray categories;
    for (const auto& e : factory) categories.addIfNotAlreadyThere (e.category);
    b.types = blend::namedTypes (request, categories);
    std::vector<size_t> pool, rest;
    for (size_t i = 0; i < factory.size(); ++i)
        if (factory[i].category != "Templates" && factory[i].name != "Init" && ! leaveOut.contains (factory[i].name))
            (b.types.isEmpty() || b.types.contains (factory[i].category) ? pool : rest).push_back (i);
    if (pool.empty()) std::swap (pool, rest);

    // the word ranking of the whole bank, and how near each sound is to the request
    std::map<const CatalogEntry*, size_t> place;
    for (size_t i = 0; i < factory.size(); ++i) place[&factory[i]] = i;
    std::vector<size_t> wordOrder;
    for (const auto& l : listed (request, (int) factory.size()))
        wordOrder.push_back (place[l.entry]);
    std::vector<double> near (factory.size(), -2.0);
    const size_t width = heard.size();
    for (size_t i = 0; i < factory.size(); ++i)
        if (const float* v = soundVectors[i]; v != nullptr)
        {
            double dot = 0.0;
            for (size_t k = 0; k < width; ++k) dot += (double) heard[k] * v[k];
            near[i] = dot;
        }

    const auto fused = [&] (const std::vector<size_t>& set, std::vector<double>& score)
    {
        std::vector<bool> in (factory.size(), false);
        for (size_t i : set) in[i] = true;
        std::vector<size_t> words, sound (set);
        for (size_t i : wordOrder) if (in[i]) words.push_back (i);
        for (size_t i : set) if (std::find (words.begin(), words.end(), i) == words.end()) words.push_back (i);
        std::stable_sort (sound.begin(), sound.end(), [&near] (size_t x, size_t y) { return near[x] > near[y]; });
        return blend::fuse (words, sound, factory.size(), &score);
    };
    std::vector<double> restScore;
    b.ranked = fused (pool, b.score);
    const auto after = fused (rest, restScore);
    b.ranked.insert (b.ranked.end(), after.begin(), after.end());
    for (size_t i : after) b.score[i] = restScore[i] - 1.0;          // (always below the pool's)

    for (size_t i : b.ranked)
    {
        if ((int) b.offered.size() >= kShortlist) break;
        b.offered.push_back (&factory[i]);
    }
    if (const auto* init = find ("Init"); init != nullptr && std::find (b.offered.begin(), b.offered.end(), init) == b.offered.end())
        b.offered.push_back (init);
    return b;
}

juce::StringArray SoundDesigner::more (const Blend& b, const CatalogEntry* chosen) const
{
    juce::StringArray names;
    if (! b.bySound)
    {
        for (const auto* option : b.offered)
            if (names.size() < kCandidates - 1 && option != chosen)
                names.add (option->name);
        return names;
    }
    std::vector<size_t> kept;
    for (size_t i = 0; i < factory.size(); ++i)
        if (&factory[i] == chosen) kept.push_back (i);
    const auto alike = [this] (size_t x, size_t y)
    {
        const float* a = soundVectors[x];
        const float* c = soundVectors[y];
        if (a == nullptr || c == nullptr) return 0.5f;          // not known: neither alike nor unlike
        double dot = 0.0;
        for (int k = 0; k < soundMap->width(); ++k) dot += (double) a[k] * c[k];
        return (float) dot;
    };
    for (size_t i : blend::spread (b.ranked, b.score, alike, kept, kCandidates - 1))
        names.add (factory[i].name);
    return names;
}

std::vector<const CatalogEntry*> SoundDesigner::candidates (const juce::String& request) const
{
    auto list = shortlist (request);
    if ((int) list.size() > kCandidates)
        list.resize ((size_t) kCandidates);
    return list;
}

Sound SoundDesigner::asStart (const CatalogEntry& entry)
{
    Sound sound = entry.sound;
    sound.patch.pack.clear();                       // the new sound is not in the factory's pack, and its tags were the old sound's
    sound.patch.tags.clear();
    return sound;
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
    startName.clear();
    lastHeard = {};
    requests.clear();
    undoSteps.clear();
}

void SoundDesigner::startNewFrom (const juce::String& factoryName)
{
    startNew();
    startName = factoryName;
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
    bool chosenStart = false;                   // the musician chose the starting point, not the model

    if (fresh)
    {
        // ---- which factory sound to begin from: the musician's choice, or the model's -----------
        const CatalogEntry* entry = startName.isNotEmpty() ? find (startName) : nullptr;
        chosenStart = entry != nullptr;
        const Blend offer = blend (request);
        const auto& options = offer.offered;
        turn.bySound = offer.bySound;
        if (entry == nullptr)
        {
            juce::StringArray names;
            juce::String listed;
            for (const auto* option : options)
            {
                names.add (option->name);
                listed << "  " << option->name << " (" << option->category << "): " << option->notes << "\n";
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
            entry = find (parseChoice (reply.text));
        }
        if (entry == nullptr) entry = find ("Init");
        if (entry == nullptr)
            return done (false, "There are no factory sounds to start from.");
        turn.startedFrom = entry->name;

        // 3 MORE: the best matches besides the one begun from
        turn.candidates.add (entry->name);
        turn.candidates.addArray (more (offer, entry));

        working = asStart (*entry);
        if (startedWith && ! chosenStart) startedWith (working, entry->name, turn.candidates);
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
                << (chosenStart ? "The starting point is the factory sound \"" + turn.startedFrom + "\", which the musician chose. "
                                : "You chose the factory sound \"" + turn.startedFrom + "\" as the starting point because it is close. ")
                << "Decide what the "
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

        // a module whose settings the change moved but left off is switched on, and routes that the
        // change has left with nothing to move go, without asking
        report.changes.addArray (switchOnEdited (candidate.patch, candidate.values, working.values));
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
        // (a change is asked for to be heard; a new sound may leave a module's settings where its start had them)
        if (! fresh)
            rulesBroken.addArray (unheardChanges (began.patch, began.values, working.patch, working.values));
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
            {
                if (const juce::String quiet = tooQuiet (heardNow, working); quiet.isNotEmpty())
                    rulesBroken.add (quiet);
                misses = aimMisses (turn.aim, heardBefore, heardNow, working);
            }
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
