// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "History.h"

#include <set>

namespace cnoidal
{

namespace
{
    constexpr juce::uint32 kJoinWithinMs = 800;        // wheel clicks and key presses that follow each other
    constexpr juce::uint32 kSameMomentMs = 60;         // two controls moved by one drag

    void joinParams (std::vector<ParamChange>& into, const std::vector<ParamChange>& more)
    {
        for (const auto& change : more)
        {
            bool found = false;
            for (auto& existing : into)
                if (existing.id == change.id)
                {
                    existing.after = change.after;
                    found = true;
                    break;
                }
            if (! found)
                into.push_back (change);
        }
    }
}

void EditHistory::add (Edit&& edit, const std::set<const cno::Wavetable*>& inUse)
{
    const juce::uint32 now = this->now();
    edit.time = now;

    bool join = false;
    if (! undoStack.empty() && ! edit.compare && ! undoStack.back().compare)
    {
        const Edit& top = undoStack.back();
        const juce::uint32 age = now - top.time;

        if (edit.isLoad)
            join = top.isLoad && top.key == edit.key;   // browsing presets is one step: undo goes back to where you started
        else if (! boundary && ! top.isLoad)
        {
            if (edit.key.isNotEmpty() && edit.key == top.key)
                join = held || age < kJoinWithinMs || (edit.sticky && top.sticky);
            else if (! edit.hasPatch && ! top.hasPatch)
                join = age < kSameMomentMs;             // one drag that moved two parameters
        }
    }

    if (join)
    {
        Edit& top = undoStack.back();
        if (edit.hasPatch)
        {
            if (! top.hasPatch)
            {
                top.patchBefore = std::move (edit.patchBefore);
                top.originBefore = edit.originBefore;
                top.hasPatch = true;
            }
            top.patchAfter = std::move (edit.patchAfter);
            top.originAfter = edit.originAfter;
        }
        joinParams (top.params, edit.params);
        top.modifiedAfter = edit.modifiedAfter;
        top.time = now;
        if (edit.isLoad)
            top.name = edit.name;
        else if (edit.key != top.key && ! top.name.contains (edit.name))
            top.name << " and " << edit.name;           // one drag that moved two controls
    }
    else
        undoStack.push_back (std::move (edit));

    boundary = false;
    redoStack.clear();
    trim (inUse);
}

void EditHistory::hold (bool down) noexcept
{
    held = down;

    // A press starts a new step - unless that very press has just made a change (a control that
    // acts on the click and then goes on being dragged), which the drag then belongs to.
    if (! down || undoStack.empty() || now() - undoStack.back().time > kSameMomentMs)
        boundary = true;
}

bool EditHistory::takeUndo (Edit& out)
{
    if (undoStack.empty())
        return false;
    out = undoStack.back();
    redoStack.push_back (std::move (undoStack.back()));
    undoStack.pop_back();
    boundary = true;
    return true;
}

bool EditHistory::takeRedo (Edit& out)
{
    if (redoStack.empty())
        return false;
    out = redoStack.back();
    undoStack.push_back (std::move (redoStack.back()));
    redoStack.pop_back();
    boundary = true;
    return true;
}

void EditHistory::clear()
{
    undoStack.clear();
    redoStack.clear();
    boundary = true;
}

void EditHistory::markSaved()
{
    // Steps run  ... -> [before | after] -> [before | after] -> now -> [before | after] -> ...
    // A load starts a different sound, so the states on its far side keep the flags they had.
    for (auto it = undoStack.rbegin(); it != undoStack.rend(); ++it)
    {
        it->modifiedAfter = true;
        if (it->isLoad) break;
        it->modifiedBefore = true;
    }
    for (auto it = redoStack.rbegin(); it != redoStack.rend(); ++it)
    {
        it->modifiedBefore = true;
        if (it->isLoad) break;
        it->modifiedAfter = true;
    }
    if (! undoStack.empty()) undoStack.back().modifiedAfter = false;
    if (! redoStack.empty()) redoStack.back().modifiedBefore = false;
    boundary = true;
}

void EditHistory::markChanged()
{
    // The reverse of markSaved. A step other than a load puts back only what it changed, so the
    // change is still there on both sides of it, and the sound still differs from the one saved.
    // (The mark was taken from the step put back: after a save, a scale chosen, then an undo and a
    // redo, showed the sound unchanged.) A load puts back a whole sound, as it was then, without
    // the change: the flags on its far side, and of the state it leads to, stay as they were.
    for (auto it = undoStack.rbegin(); it != undoStack.rend() && ! it->isLoad; ++it)
        it->modifiedBefore = it->modifiedAfter = true;
    for (auto it = redoStack.rbegin(); it != redoStack.rend() && ! it->isLoad; ++it)
        it->modifiedBefore = it->modifiedAfter = true;
}

void EditHistory::trim (const std::set<const cno::Wavetable*>& inUse)
{
    while ((int) undoStack.size() > kMaxSteps)
        undoStack.pop_front();

    // Wavetables are megabytes each. The oldest steps go when the history is holding on to too many
    // that nothing else holds. (Those of the sound playing and of the other side of A/B are not
    // counted: they stay whatever goes. Counted, two sounds with imported tables of their own came
    // near the limit before any step was taken, and comparing them cost the steps before.)
    for (;;)
    {
        std::set<const cno::Wavetable*> seen (inUse);
        int frames = 0;
        for (const auto& e : undoStack)
            if (e.hasPatch)
                for (const auto* patch : { &e.patchBefore, &e.patchAfter })
                    for (const auto& entry : patch->userTables)
                        if (entry.second != nullptr && seen.insert (entry.second.get()).second)
                            frames += entry.second->numFrames();

        if (frames <= kMaxTableFrames || undoStack.size() <= 1)
            break;
        undoStack.pop_front();
    }
}

} // namespace cnoidal
