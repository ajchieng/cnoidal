#include "PresetManager.h"
#include "FactoryBank.h"
#include "Library.h"
#include "SafeFile.h"
#include "SafeJson.h"

#include "CnoidalAssets.h"

namespace cnoidal
{

namespace
{
    // Display order of the factory categories; anything else follows alphabetically.
    const char* const kCategoryOrder[] = { "Templates", "Bass", "Lead", "Pad", "Pluck", "Keys", "Chords", "Strings", "Brass",
                                           "Bells", "Arp", "Sequence", "Texture", "Cinematic", "FX", "Vocal", "Drums", "User" };

    int categoryRank (const juce::String& c)
    {
        for (int i = 0; i < (int) (sizeof (kCategoryOrder) / sizeof (kCategoryOrder[0])); ++i)
            if (c == kCategoryOrder[i]) return i;
        return 1000;
    }

    struct Sorter
    {
        static int compareElements (const PresetInfo& a, const PresetInfo& b)
        {
            const int ra = categoryRank (a.category), rb = categoryRank (b.category);
            if (ra != rb) return ra < rb ? -1 : 1;
            const int c = a.category.compareIgnoreCase (b.category);
            if (c != 0) return c;
            const int n = a.name.compareNatural (b.name);
            if (n != 0) return n;
            return a.factory == b.factory ? 0 : (a.factory ? -1 : 1);       // a user copy follows the factory original
        }
    };
}

// The factory bank is the same for every instance, so it is read once per process: its index only.
// A development build reads the file CNOIDAL_FACTORY_BANK names instead, if it is set (for trying
// the browser and ASK on a bank larger than the real one).
static const FactoryBank& factoryBank()
{
    static const FactoryBank bank = []
    {
        FactoryBank b;
       #if CNOIDAL_DEVELOPMENT
        static juce::MemoryBlock fromFile;
        if (const auto path = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_FACTORY_BANK", {}); path.isNotEmpty())
            if (juce::File (path).loadFileAsData (fromFile) && b.open (fromFile.getData(), fromFile.getSize()))
                return b;
       #endif
        for (int i = 0; i < CnoidalAssets::namedResourceListSize; ++i)
        {
            if (juce::String::fromUTF8 (CnoidalAssets::originalFilenames[i]) != "factory.cnobank")
                continue;
            int size = 0;
            const char* data = CnoidalAssets::getNamedResource (CnoidalAssets::namedResourceList[i], size);
            if (data != nullptr && size > 0)
                b.open (data, (size_t) size);
            break;
        }
        return b;
    }();
    return bank;
}

static const juce::Array<PresetInfo>& factoryPresets()
{
    static const juce::Array<PresetInfo> list = []
    {
        const auto& bank = factoryBank();
        juce::Array<PresetInfo> found;
        found.ensureStorageAllocated (bank.size());
        for (int i = 0; i < bank.size(); ++i)
        {
            const auto& e = bank.entry (i);
            PresetInfo info;
            info.factory = true;
            info.bankIndex = i;
            info.name = e.name;
            info.category = e.category.isNotEmpty() ? e.category : juce::String ("Factory");
            info.author = e.author;
            info.pack = e.pack;
            info.notes = e.notes;
            info.tags = e.tags;
            info.shape = e.shape;
            found.add (std::move (info));
        }
        return found;
    }();
    return list;
}

PresetManager::PresetManager()
{
}

void PresetManager::scanOnce() const
{
    if (scanned.load (std::memory_order_acquire))
        return;
    const juce::ScopedLock sl (scanLock);
    if (! scanned.load())
        const_cast<PresetManager*> (this)->rescan();
}

void PresetManager::rescan()
{
    const juce::ScopedLock sl (scanLock);
    list = factoryPresets();

    // The categories are folders one level down. Only the folder and those are read, one at a
    // time (so a link that loops back leads nowhere), and every entry counts towards the limit,
    // preset or not, so a folder with a great many files is read only so far.
    const juce::File dir = Library::presetDir();
    if (dir.isDirectory())
    {
        int looked = 0, found = 0;
        const auto read = [&] (const juce::File& folder, bool top, juce::Array<juce::File>* categories)
        {
            for (const auto& entry : juce::RangedDirectoryIterator (folder, false, "*", juce::File::findFilesAndDirectories))
            {
                if (++looked > kMaxEntriesRead || found >= kMaxUserPresets)
                    return;
                const juce::File f = entry.getFile();
                if (entry.isDirectory())
                {
                    if (categories != nullptr)
                        categories->add (f);
                    continue;
                }
                if (! f.hasFileExtension (fileExtension()))
                    continue;
                PresetInfo info;
                info.factory = false;
                info.file = f;
                info.name = f.getFileNameWithoutExtension();
                info.category = top ? juce::String ("User") : folder.getFileName();
                if (! list.contains (info))             // "X" loose in the folder and "User/X" would otherwise be two of the same
                {
                    list.add (info);
                    ++found;
                }
            }
        };
        juce::Array<juce::File> categories;
        read (dir, true, &categories);
        for (const auto& folder : categories)
            read (folder, false, nullptr);
    }

    Sorter sorter;
    list.sort (sorter, true);
    ++listRevision;
    scanned.store (true, std::memory_order_release);
}

juce::StringArray PresetManager::categories() const
{
    scanOnce();
    juce::StringArray c;
    for (const auto& p : list) c.addIfNotAlreadyThere (p.category);
    return c;
}

juce::StringArray PresetManager::packs() const
{
    juce::StringArray found;
    for (const auto& p : factoryPresets())
        if (p.pack.isNotEmpty())
            found.addIfNotAlreadyThere (p.pack);
    return found;
}

int PresetManager::indexOf (const juce::String& name, const juce::String& category, bool preferUser) const
{
    scanOnce();
    int other = -1;
    for (int i = 0; i < list.size(); ++i)
    {
        const auto& p = list.getReference (i);
        if (p.name != name || (category.isNotEmpty() && p.category != category))
            continue;
        if (p.factory != preferUser)
            return i;
        if (other < 0)
            other = i;
    }
    return other;
}

juce::var PresetManager::load (const PresetInfo& info, juce::String& error) const
{
    juce::String text;
    if (info.factory)
        text = factoryBank().text (info.bankIndex);
    else if (info.file.existsAsFile())
    {
        if (info.file.getSize() > (juce::int64) kMaxPresetBytes)
        {
            error = "The preset \"" + info.name + "\" is too large to load.";
            return {};
        }
        text = info.file.loadFileAsString();
    }

    if (text.isEmpty())
    {
        error = "Could not open the preset \"" + info.name + "\".";
        return {};
    }

    juce::var parsed;
    const juce::Result r = parseJson (text, parsed, kMaxPresetBytes);
    if (r.failed() || ! parsed.isObject())
    {
        error = "The preset \"" + info.name + "\" is damaged.";
        return {};
    }
    return parsed;
}

juce::String PresetManager::legalName (const juce::String& name)
{
    // No control characters at all.
    juce::String plain;
    for (auto p = name.getCharPointer(); ! p.isEmpty();)
    {
        const juce::juce_wchar c = p.getAndAdvance();
        if (c >= 0x20 && c != 0x7f)
            plain += c;
    }

    // "Night / Drive" loses its slash; do not leave the two spaces that were around it
    juce::StringArray words;
    words.addTokens (juce::File::createLegalFileName (plain), " \t", {});
    words.removeEmptyStrings();
    juce::String clean = words.joinIntoString (" ").substring (0, 64).trim();

    // A name must not lead anywhere but where it is put: "~" is the home folder, "." and ".."
    // are the folder itself and the one above, and a leading dot hides the file. Windows also
    // refuses trailing dots and a few names of its own.
    while (clean.startsWithChar ('~') || clean.startsWithChar ('.') || clean.startsWithChar (' '))
        clean = clean.substring (1);
    while (clean.endsWithChar ('.') || clean.endsWithChar (' '))
        clean = clean.dropLastCharacters (1);
    const juce::String stem = clean.upToFirstOccurrenceOf (".", false, false).toUpperCase();
    static const juce::StringArray reserved { "CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
                                              "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9" };
    if (reserved.contains (stem))
        clean = clean + " Preset";
    return clean;
}

juce::File PresetManager::save (const juce::String& name, const juce::String& category, const juce::var& data, juce::String& error)
{
    const juce::String cleanName = legalName (name);
    const juce::String cleanCategory = legalName (category.isEmpty() ? juce::String ("User") : category);
    if (cleanName.isEmpty())
    {
        error = "Please give the preset a name.";
        return {};
    }

    const juce::File root = Library::presetDir();
    const juce::File dir = root.getChildFile (cleanCategory);
    if (! dir.isAChildOf (root) || dir.getParentDirectory() != root)            // (one folder down, and nowhere else)
    {
        error = "\"" + category + "\" cannot be used as a category.";
        return {};
    }
    if (! dir.isDirectory() && dir.createDirectory().failed())
    {
        error = "Could not create the folder " + dir.getFullPathName();
        return {};
    }

    const juce::File file = dir.getChildFile (cleanName + fileExtension());
    if (! replaceFileSafely (file, juce::JSON::toString (data, false)))
    {
        error = "Could not write " + file.getFullPathName();
        return {};
    }
    rescan();
    return file;
}

bool PresetManager::remove (const PresetInfo& info)
{
    if (info.factory || ! info.file.existsAsFile())
        return false;
    const bool ok = info.file.moveToTrash();
    rescan();
    return ok;
}

} // namespace cnoidal
