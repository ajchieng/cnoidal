// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Controllers.h"
#include "Settings.h"

#include "Engine/Params.h"

namespace cnoidal
{

ControllerMap& ControllerMap::shared()
{
    static ControllerMap instance;
    return instance;
}

ControllerMap::ControllerMap()
{
    for (auto& m : map) m.store (-1);
    reload();
}

bool ControllerMap::canLearn (int cc) noexcept
{
    if (cc < 0 || cc > 119)  return false;      // 120 and up are channel mode messages
    if (cc == 0 || cc == 32) return false;      // bank select
    if (cc == 6 || cc == 38) return false;      // data entry
    if (cc == 64)            return false;      // the sustain pedal
    if (cc >= 96 && cc <= 101) return false;    // data increment / decrement, NRPN and RPN numbers
    return true;
}

int ControllerMap::controllerFor (int paramId) const noexcept
{
    if (paramId < 0)
        return -1;
    for (int cc = 0; cc < 128; ++cc)
        if (map[cc].load (std::memory_order_relaxed) == paramId)
            return cc;
    return -1;
}

bool ControllerMap::isEmpty() const noexcept
{
    for (const auto& m : map)
        if (m.load (std::memory_order_relaxed) >= 0)
            return false;
    return true;
}

// Each change is made to the assignments as the settings file holds them now, not to this
// program's copy, so assignments another program made since are kept; then the copy is read again.
// Where the file cannot be written the change is made to the copy only, and lasts while this
// program runs (reading the file again would put back what it held).
void ControllerMap::assign (int cc, int paramId)
{
    if (! canLearn (cc) || paramId < 0 || paramId >= cno::kNumParams)
        return;
    const juce::String id (cno::paramInfo (paramId).id);
    const bool written = settings::updateControllers ([&] (std::map<int, juce::String>& m)
    {
        for (auto it = m.begin(); it != m.end();)
            it = (it->first == cc || it->second == id) ? m.erase (it) : std::next (it);
        m[cc] = id;
    });
    for (auto& m : map)                                     // (at once here, even where the file cannot be written)
        if (m.load() == paramId)
            m.store (-1);
    map[cc].store (paramId);
    if (written)
        reload();
    else
        ++changes;
}

void ControllerMap::forget (int paramId)
{
    if (paramId < 0 || paramId >= cno::kNumParams)
        return;
    const juce::String id (cno::paramInfo (paramId).id);
    const bool written = settings::updateControllers ([&] (std::map<int, juce::String>& m)
    {
        for (auto it = m.begin(); it != m.end();)
            it = it->second == id ? m.erase (it) : std::next (it);
    });
    for (auto& m : map)
        if (m.load() == paramId)
            m.store (-1);
    if (written)
        reload();
    else
        ++changes;
}

void ControllerMap::forgetAll()
{
    const bool written = settings::updateControllers ([] (std::map<int, juce::String>& m) { m.clear(); });
    for (auto& m : map) m.store (-1);
    if (written)
        reload();
    else
        ++changes;
}

void ControllerMap::reloadIfChanged()
{
    if (settings::lastChanged() != seen)
        reload();
}

void ControllerMap::reload()
{
    seen = settings::lastChanged();
    if (! settings::file().existsAsFile())
        return;                                             // (nothing written anywhere, perhaps nowhere to write: what is here stays)

    int fresh[128];
    for (auto& f : fresh) f = -1;
    for (const auto& entry : settings::controllers())
    {
        const int id = cno::findParam (entry.second.toStdString());
        if (canLearn (entry.first) && id >= 0)
            fresh[entry.first] = id;
    }
    for (int cc = 0; cc < 128; ++cc)
        map[cc].store (fresh[cc]);
    ++changes;
}

} // namespace cnoidal
