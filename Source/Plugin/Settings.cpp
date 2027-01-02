// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Settings.h"
#include "Library.h"
#include "SafeFile.h"
#include "SafeJson.h"

#include "CnoidalAssets.h"

#if JUCE_MAC || JUCE_LINUX
 #include <cerrno>
 #include <fcntl.h>
 #include <sys/file.h>
 #include <unistd.h>
#endif

namespace cnoidal::settings
{

namespace
{
    juce::CriticalSection& lock()
    {
        static juce::CriticalSection l;
        return l;
    }

    // Several programs can use the file at once (hosts, the standalone application). A change
    // reads it, changes it and writes it holding a lock on a file beside it (on Windows, a lock
    // known to the system by name), so no other program's change can fall between the reading and
    // the writing and be lost. The lock is waited for kLockWaitMs at most (another program holds
    // it for a few milliseconds; a wait without end held whatever thread was saving a setting,
    // the message thread among them), and without it nothing is written: held says whether it
    // came. (A lock that could not be opened, or did not come in time, used to be written through
    // anyway, over the change another program was making.)
    constexpr int kLockWaitMs = 5000;

    struct OtherPrograms
    {
        OtherPrograms()
        {
           #if JUCE_MAC || JUCE_LINUX
            const juce::File f = file().getSiblingFile ("Settings.lock");
            if (f.getParentDirectory().createDirectory().wasOk())
            {
                const char* path = f.getFullPathName().toRawUTF8();
                handle = ::open (path, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
                if (handle < 0)
                    handle = ::open (path, O_RDONLY | O_CLOEXEC);        // (one there that may not be written to can still be locked)
            }
            if (handle >= 0)
            {
                const juce::uint32 start = juce::Time::getMillisecondCounter();
                for (;;)
                {
                    if (::flock (handle, LOCK_EX | LOCK_NB) == 0)
                    {
                        held = true;
                        break;
                    }
                    if ((errno != EWOULDBLOCK && errno != EINTR) || juce::Time::getMillisecondCounter() - start >= (juce::uint32) kLockWaitMs)
                        break;
                    juce::Thread::sleep (2);
                }
            }
           #else
            held = named.enter (kLockWaitMs);
           #endif
        }
        ~OtherPrograms()
        {
           #if JUCE_MAC || JUCE_LINUX
            if (handle >= 0)
                ::close (handle);
           #else
            if (held)
                named.exit();
           #endif
        }
        bool held = false;
       #if JUCE_MAC || JUCE_LINUX
        int handle = -1;
       #else
        juce::InterProcessLock named { "Cnoidal Settings " + juce::String::toHexString (file().getFullPathName().hashCode64()) };
       #endif
    };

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

    // The file as it is, to be changed and written back. One that is there and cannot be read (a
    // comma missing after a change by hand, a write cut short) is moved aside first, as
    // Settings.damaged.json: writing over it used to leave only the one setting being changed,
    // every MIDI controller assignment gone.
    juce::var readToChange()
    {
        const juce::File f = file();
        juce::var parsed;
        if (f.existsAsFile() && f.getSize() > 0
             && ! (parseJsonFile (f, parsed, kMaxSettingsBytes).wasOk() && parsed.isObject()))
        {
            const juce::File aside = f.getSiblingFile ("Settings.damaged.json");
            aside.deleteFile();
            f.moveFileTo (aside);
        }
        return read();
    }

    bool writeAll (const juce::var& all)                    // (false: not written. A host that may not write here keeps no settings)
    {
        const juce::File f = file();
        return f.getParentDirectory().createDirectory().wasOk() && replaceFileSafely (f, juce::JSON::toString (all, false));
    }

    void write (const juce::Identifier& key, const juce::var& value)
    {
        const juce::ScopedLock sl (lock());
        const OtherPrograms others;
        if (! others.held)
            return;                                         // (not written: see OtherPrograms)
        juce::var all = readToChange();
        if (all.getProperty (key, {}) == value)
            return;
        all.getDynamicObject()->setProperty (key, value);
        writeAll (all);
    }

    std::map<int, juce::String> controllersIn (const juce::var& all)
    {
        std::map<int, juce::String> map;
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

    juce::var controllersVar (const std::map<int, juce::String>& map)
    {
        auto* object = new juce::DynamicObject();
        for (const auto& entry : map)
            object->setProperty (juce::Identifier (juce::String (entry.first)), entry.second);
        return juce::var (object);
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

bool keepTuning()
{
    const juce::ScopedLock sl (lock());
    return (bool) read().getProperty ("keepTuning", false);
}

void setKeepTuning (bool keep)
{
    write ("keepTuning", keep);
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
    const juce::var all = read();                        // holds on to the object that is read below
    return controllersIn (all);
}

void setControllers (const std::map<int, juce::String>& map)
{
    write ("controllers", controllersVar (map));
}

bool updateControllers (const std::function<void (std::map<int, juce::String>&)>& change)
{
    const juce::ScopedLock sl (lock());
    const OtherPrograms others;
    if (! others.held)
        return false;                                       // (the change is kept in this program's copy: see ControllerMap)
    juce::var all = readToChange();
    auto map = controllersIn (all);
    const auto before = map;
    change (map);
    if (map == before)
        return true;
    all.getDynamicObject()->setProperty ("controllers", controllersVar (map));
    return writeAll (all);
}

juce::Time lastChanged()
{
    return file().getLastModificationTime();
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
