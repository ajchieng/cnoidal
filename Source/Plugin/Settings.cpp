#include "Settings.h"
#include "Library.h"
#include "SafeFile.h"
#include "SafeJson.h"

#include "CnoidalAssets.h"

namespace cnoidal::settings
{

namespace
{
    juce::CriticalSection& lock()
    {
        static juce::CriticalSection l;
        return l;
    }

    // The file is tiny and rarely touched, so it is read afresh every time: that keeps several
    // hosts running at once from overwriting each other's changes with stale copies.
    juce::var read()
    {
        const juce::File f = file();
        juce::var parsed;
        if (f.existsAsFile() && parseJsonFile (f, parsed, kMaxSettingsBytes).wasOk() && parsed.isObject())
            return parsed;
        return juce::var (new juce::DynamicObject());
    }

    void write (const juce::Identifier& key, const juce::var& value)
    {
        const juce::ScopedLock sl (lock());
        juce::var all = read();
        if (all.getProperty (key, {}) == value)
            return;
        all.getDynamicObject()->setProperty (key, value);

        const juce::File f = file();
        if (f.getParentDirectory().createDirectory().wasOk())
            replaceFileSafely (f, juce::JSON::toString (all, false));    // a host that may not write here simply keeps no settings
    }
}

juce::File file()
{
    // with the user folder moved (the tests do that), the settings move with it
    const juce::String moved = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (moved.isNotEmpty() && juce::File::isAbsolutePath (moved))
        return Library::userRoot().getChildFile ("Settings.json");

    juce::File dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    dir = dir.getChildFile ("Application Support");
   #endif
    return dir.getChildFile ("Cnoidal").getChildFile ("Settings.json");
}

float windowScale()
{
    const juce::ScopedLock sl (lock());
    const double scale = (double) read().getProperty ("windowScale", 1.0);
    return std::isfinite (scale) ? juce::jlimit (0.7f, 2.0f, (float) scale) : 1.0f;
}

void setWindowScale (float scale)
{
    write ("windowScale", juce::roundToInt (juce::jlimit (0.7f, 2.0f, scale) * 100.0f) / 100.0);
}

bool nightChart()
{
    const juce::ScopedLock sl (lock());
    return (bool) read().getProperty ("nightChart", false);
}

void setNightChart (bool night)
{
    write ("nightChart", night);
}

juce::String author()
{
    const juce::ScopedLock sl (lock());
    return read().getProperty ("author", juce::String()).toString().substring (0, 64);
}

void setAuthor (const juce::String& name)
{
    write ("author", name.trim().substring (0, 64));
}

std::map<int, juce::String> controllers()
{
    const juce::ScopedLock sl (lock());
    std::map<int, juce::String> map;
    const juce::var all = read();                        // holds on to the object that is read below
    if (auto* object = all.getProperty ("controllers", {}).getDynamicObject())
    {
        for (const auto& entry : object->getProperties())
        {
            const juce::String number = entry.name.toString(), id = entry.value.toString();
            if (number.containsOnly ("0123456789") && number.length() <= 3 && number.getIntValue() < 128 && id.isNotEmpty())
                map[number.getIntValue()] = id;
        }
    }
    return map;
}

void setControllers (const std::map<int, juce::String>& map)
{
    auto* object = new juce::DynamicObject();
    for (const auto& entry : map)
        object->setProperty (juce::Identifier (juce::String (entry.first)), entry.second);
    write ("controllers", juce::var (object));
}

static juce::File writeBuiltIn (const char* name)
{
    for (int i = 0; i < CnoidalAssets::namedResourceListSize; ++i)
    {
        if (juce::String::fromUTF8 (CnoidalAssets::originalFilenames[i]) != name)
            continue;

        int size = 0;
        const char* data = CnoidalAssets::getNamedResource (CnoidalAssets::namedResourceList[i], size);
        const juce::File page = file().getSiblingFile (name);
        if (data != nullptr && size > 0 && page.getParentDirectory().createDirectory().wasOk()
             && page.replaceWithData (data, (size_t) size))
            return page;
        break;
    }
    return {};
}

juce::File manualPage()     { return writeBuiltIn ("Cnoidal Manual.html"); }
juce::File licencesPage()   { return writeBuiltIn ("Cnoidal Licences.txt"); }

} // namespace cnoidal::settings
