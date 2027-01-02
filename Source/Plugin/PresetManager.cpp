// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "PresetManager.h"
#include "FactoryBank.h"
#include "Library.h"
#include "Patch.h"
#include "SafeFile.h"
#include "SafeJson.h"

#include "CnoidalAssets.h"

#include <map>

#if JUCE_MAC || JUCE_LINUX
 #include <sys/stat.h>
#endif

namespace cnoidal
{

namespace
{
    // When a folder last changed, as finely as the system records it. juce::File gives whole
    // seconds on Linux, so a preset put there in the same second as the last scan went unseen.
    juce::int64 folderTime (const juce::File& folder)
    {
       #if JUCE_MAC || JUCE_LINUX
        struct stat info;
        if (::stat (folder.getFullPathName().toRawUTF8(), &info) != 0)
            return 0;
        #if JUCE_MAC
        return (juce::int64) info.st_mtimespec.tv_sec * 1000000000 + (juce::int64) info.st_mtimespec.tv_nsec;
        #else
        return (juce::int64) info.st_mtim.tv_sec * 1000000000 + (juce::int64) info.st_mtim.tv_nsec;
        #endif
       #else
        return folder.getLastModificationTime().toMilliseconds();
       #endif
    }

    // A name as macOS compares it. Unicode spells an accented letter two ways (one character, or
    // the plain letter with the accent after it), and the file systems of macOS find a file by
    // either; JUCE lists every name there in the first, whatever the disk holds. A category or a
    // name typed or pasted in the second (as some programs give it) was saved into the folder or
    // over the file it named, and then not found as the preset it was saved as, since
    // juce::String takes the two for different names: the browser lost its place. Elsewhere they
    // are two different files, and the name is left as it is.
    juce::String normalForm (const juce::String& name)
    {
       #if JUCE_MAC
        for (auto p = name.toRawUTF8(); *p != 0; ++p)
            if ((unsigned char) *p >= 0x80)                 // (plain ASCII has only the one spelling)
                return name.convertToPrecomposedUnicode();
       #endif
        return name;
    }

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

void PresetManager::rescanIfChanged()
{
    const juce::ScopedLock sl (scanLock);
    if (scanned.load())
    {
        // A folder's time changes when a file in it is added, removed or renamed (saving a preset
        // writes a new file and renames it into place), so the folders the scan read say whether
        // the list could be any different. Reading the whole folder each time the browser opened
        // cost a moment with thousands of presets.
        bool same = ! foldersRead.empty();
        for (const auto& [folder, when] : foldersRead)
            same = same && folderTime (folder) == when;
        if (same)
            return;
    }
    rescan();
}

void PresetManager::rescan()
{
    const juce::ScopedLock sl (scanLock);
    list = factoryPresets();
    foldersRead.clear();
    moreThanListed = false;

    // The categories are folders one level down. Only the folder and those are read, one at a
    // time (so a link that loops back leads nowhere), and every entry counts towards the limit,
    // preset or not, so a folder with a great many files is read only so far. With the list full
    // (kMaxUserPresets) the reading goes on just until it meets one more sound, so that the
    // browser can say that some are left out: it stopped there without a word.
    const juce::File dir = Library::presetDir();
    foldersRead.emplace_back (dir, folderTime (dir));      // (a folder made later counts as a change)
    if (dir.isDirectory())
    {
        int looked = 0, found = 0;
        std::map<juce::String, int> userIndex;      // "category/name" of the user presets listed so far, and where
        const auto read = [&] (const juce::File& folder, bool top, juce::Array<juce::File>* categories)
        {
            if (! top)
                foldersRead.emplace_back (folder, folderTime (folder));
            for (const auto& entry : juce::RangedDirectoryIterator (folder, false, "*", juce::File::findFilesAndDirectories))
            {
                if (++looked > kMaxEntriesRead || moreThanListed)
                    return;
                const juce::File f = entry.getFile();
                if (entry.isDirectory())
                {
                    if (categories != nullptr)
                        categories->add (f);
                    continue;
                }
                if (! f.hasFileExtension (fileExtension()) || ! isPlainFile (f))      // (a device or a pipe so named is no preset)
                    continue;
                PresetInfo info;
                info.factory = false;
                info.file = f;
                info.modified = entry.getModificationTime();
                const juce::String fileName = f.getFileNameWithoutExtension(), folderName = top ? juce::String ("User") : folder.getFileName();
                // Listed as the sound loaded from it is named, held to the length a sound's name and
                // category are read back with (Patch::fromVar). A file or folder named longer (a
                // pack's, or one renamed in the Finder) was listed whole and, once the project was
                // saved and opened again, no longer found as the preset it had loaded.
                info.name = fileName.substring (0, Patch::kMaxNameLength);
                info.category = folderName.substring (0, Patch::kMaxNameLength);
                // "X" loose in the folder and "User/X" would otherwise be two of the same. The one in
                // the User folder is the one saving as User / X writes, so it is the one listed: the
                // loose one used to hide a preset that had just been saved. (Looked up by name: going
                // through the list for each file took millions of comparisons with thousands of them.)
                // By the whole names: two files alike in their first 64 letters are two presets.
                const juce::String key = folderName + "/" + fileName;
                if (found >= kMaxUserPresets)
                {
                    moreThanListed = userIndex.count (key) == 0;       // (one listed already, from its other place, is not one more)
                    continue;
                }
                const auto [at, isNew] = userIndex.try_emplace (key, list.size());
                if (isNew)
                {
                    list.add (info);
                    ++found;
                }
                else if (! top)
                {
                    list.getReference (at->second).file = f;
                    list.getReference (at->second).modified = info.modified;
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
    const juce::String wantedName = normalForm (name), wantedCategory = normalForm (category);
    for (int i = 0; i < list.size(); ++i)
    {
        const auto& p = list.getReference (i);
        // (see matchSpelling; the names listed are in the spelling normalForm gives already, as
        // JUCE lists them, so only the one asked for is put into it)
        if ((p.name != name && p.name != wantedName)
             || (category.isNotEmpty() && ! p.category.equalsIgnoreCase (category) && ! p.category.equalsIgnoreCase (wantedCategory)))
            continue;
        if (p.factory != preferUser)
            return i;
        if (other < 0)
            other = i;
    }
    return other;
}

int PresetManager::indexOfOrigin (const juce::String& name, const juce::String& category, const PresetOrigin& origin) const
{
    if (origin.kind == PresetOrigin::Kind::elsewhere)
        return -1;
    scanOnce();
    const bool user = origin.isUser();
    if (user && origin.file != juce::File())
    {
        // that very file (spelled as the list spells it: see normalForm)
        const juce::String wanted = normalForm (origin.file.getFullPathName());
        for (int i = 0; i < list.size(); ++i)
            if (const auto& p = list.getReference (i); ! p.factory && (p.file == origin.file || normalForm (p.file.getFullPathName()) == wanted))
                return i;
        return -1;
    }
    const juce::String wantedName = normalForm (name), wantedCategory = normalForm (category);
    for (int i = 0; i < list.size(); ++i)
    {
        const auto& p = list.getReference (i);
        if (p.factory != user && (p.name == name || p.name == wantedName)
             && (category.isEmpty() || p.category.equalsIgnoreCase (category) || p.category.equalsIgnoreCase (wantedCategory)))
            return i;
    }
    return -1;
}

juce::var PresetManager::load (const PresetInfo& info, juce::String& error) const
{
    juce::String text;
    if (info.factory)
        text = factoryBank().text (info.bankIndex);
    else if (info.file.exists())
    {
        if (info.file.getSize() > (juce::int64) kMaxPresetBytes)
        {
            error = "The preset \"" + info.name + "\" is too large to load.";
            return {};
        }
        readTextFile (info.file, text, kMaxPresetBytes);       // (nothing, from a device or a pipe, or a file grown past the limit)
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
    // No control characters at all. (And no half of a surrogate pair: see joinSurrogates.)
    const juce::String typed = withSurrogatesJoined (name);
    juce::String plain;
    for (auto p = typed.getCharPointer(); ! p.isEmpty();)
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

void PresetManager::matchSpelling (juce::String& name, juce::String& category)
{
    // the one spelled exactly the same wins (a file system that minds capitals may hold both); on
    // macOS that includes one whose accents are spelled the other way (see normalForm)
    const auto closest = [] (const juce::File& folder, const juce::String& wanted, int what, const juce::String& pattern) -> juce::String
    {
        const juce::String wantedForm = normalForm (wanted);
        juce::String other;
        int looked = 0;
        for (const auto& entry : juce::RangedDirectoryIterator (folder, false, pattern, what))
        {
            if (++looked > kMaxEntriesRead)
                break;
            const juce::File f = entry.getFile();
            const juce::String n = what == juce::File::findDirectories ? f.getFileName() : f.getFileNameWithoutExtension();
            const juce::String form = normalForm (n);
            if (n == wanted || form == wantedForm)
                return n;
            if (other.isEmpty() && form.equalsIgnoreCase (wantedForm))
                other = n;
        }
        return other.isNotEmpty() ? other : wanted;
    };
    const juce::File root = Library::presetDir();
    if (! root.isDirectory() || category.isEmpty())
        return;
    category = closest (root, category, juce::File::findDirectories, "*");
    const juce::File dir = root.getChildFile (category);
    if (dir.isDirectory() && name.isNotEmpty())
        name = closest (dir, name, juce::File::findFiles, "*" + fileExtension());
}

PresetManager::Destination PresetManager::destination (const juce::String& name, const juce::String& category)
{
    Destination d;
    d.name = legalName (name);
    d.category = legalName (category);
    if (d.category.isEmpty())                       // (after cleaning: "   " and "..." clean to nothing)
        d.category = "User";
    matchSpelling (d.name, d.category);
    if (d.name.isEmpty())
    {
        d.error = "Please give the preset a name.";
        return d;
    }

    const juce::File root = Library::presetDir();
    const juce::File dir = root.getChildFile (d.category);
    if (! dir.isAChildOf (root) || dir.getParentDirectory() != root)            // (one folder down, and nowhere else)
    {
        d.error = "\"" + category + "\" cannot be used as a category.";
        return d;
    }
    d.file = dir.getChildFile (d.name + fileExtension());
    d.exists = d.file.exists() || d.file.isSymbolicLink();                      // (a link to nothing is there too)
    return d;
}

juce::File PresetManager::save (const juce::String& name, const juce::String& category, const juce::var& data, juce::String& error,
                                const juce::File* mayReplace)
{
    // Looked at again now, as the file is written: what the dialog showed may be out of date.
    const Destination d = destination (name, category);
    if (d.error.isNotEmpty())
    {
        error = d.error;
        return {};
    }
    const juce::String cleanName = d.name, cleanCategory = d.category;
    const juce::File file = d.file, dir = file.getParentDirectory();
    if (mayReplace != nullptr && d.exists && file != *mayReplace)
    {
        error = "A preset called \"" + cleanName + "\" is already in " + cleanCategory + ", and it was not the one this save was to replace. "
                "It was left as it is: SAVE again replaces it.";
        return {};
    }
    if (! dir.isDirectory() && dir.createDirectory().failed())
    {
        error = "Could not create the folder " + dir.getFullPathName();
        return {};
    }

    // A link is saved through only to a preset that is there already: one kept in a synced folder
    // and linked in. A link to any other file, or to none, is not the player's preset but
    // something that came with the folder's contents, and saving through it wrote a file of
    // someone else's choosing, anywhere the player may write (see replaceFileSafely).
    if (file.isSymbolicLink())
    {
        juce::var there;
        if (parseJsonFile (file, there, kMaxPresetBytes).failed() || ! there.isObject()
             || ! (there.hasProperty ("cnoidal") || there.hasProperty ("soliton")))
        {
            error = "\"" + cleanName + "\" in " + cleanCategory + " is a link to something that is not a Cnoidal preset, so the sound was not saved over it. "
                    "Save it under another name.";
            return {};
        }
    }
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
