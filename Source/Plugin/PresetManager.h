// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - preset list: the factory bank built into the plug-in plus the user's own folder.
#pragma once

#include <juce_core/juce_core.h>

#include <atomic>
#include <utility>
#include <vector>

namespace cnoidal
{

// Where the sound playing came from, as far as the preset list goes: a factory sound, a file in
// the user's folder (that very file), or anywhere else (a file imported from elsewhere, a sound
// from ASK), which is no entry of the list, whatever it is called. The list's entry for the sound
// used to be looked up by name: an imported "Twin" found the user's own Twin, and the browser's
// SHOW FILE and DELETE acted on it.
struct PresetOrigin
{
    enum class Kind { factory, user, elsewhere };
    Kind kind = Kind::factory;
    juce::File file;            // user: the file it was loaded from or saved as; empty where that is not known (a project reopened)

    static PresetOrigin userFile (const juce::File& f)      { return { Kind::user, f }; }
    static PresetOrigin from (Kind k)                       { return { k, {} }; }
    bool isUser() const noexcept                            { return kind == Kind::user; }
    bool operator== (const PresetOrigin& o) const noexcept  { return kind == o.kind && file == o.file; }
    bool operator!= (const PresetOrigin& o) const noexcept  { return ! (*this == o); }

    // As a project keeps it ("factory", "user", "elsewhere"); anything else reads as `otherwise`.
    juce::String text() const                               { return kind == Kind::user ? "user" : kind == Kind::elsewhere ? "elsewhere" : "factory"; }
    static PresetOrigin fromText (const juce::String& t, PresetOrigin otherwise)
    {
        return t == "user" ? from (Kind::user) : t == "elsewhere" ? from (Kind::elsewhere) : t == "factory" ? from (Kind::factory) : otherwise;
    }
};

struct PresetInfo
{
    juce::String name, category, author;
    bool factory = true;
    int bankIndex = -1;         // factory: its place in the bank (FactoryBank)
    juce::File file;            // user: the .cnopreset file
    juce::Time modified;        // user: the file's, when the folder was read

    // Factory sounds only (a user preset is listed by its file name, unread):
    juce::String pack, notes;
    juce::StringArray tags;
    std::vector<float> shape;   // oscillator A's wave for the browser; empty for a sample or grains

    bool operator== (const PresetInfo& o) const noexcept { return factory == o.factory && name == o.name && category == o.category; }
};

class PresetManager
{
public:
    PresetManager();

    // The list is made the first time it is asked for, not when the plug-in is made: a host
    // scanning its plug-ins, or a project with many instances, does not wait for the user folder.
    void rescan();                                               // re-reads the user folder
    void rescanIfChanged();                                      // ... if a file has come or gone there since it was last read
    const juce::Array<PresetInfo>& presets() const              { scanOnce(); return list; }
    int revision() const noexcept                               { return listRevision.load(); }    // goes up each time the list is made again
    juce::StringArray categories() const;
    juce::StringArray packs() const;                            // of the factory sounds, in bank order

    // A user preset may carry the same name and category as a factory one; preferUser says which
    // of the two is meant. An empty category matches any.
    int indexOf (const juce::String& name, const juce::String& category, bool preferUser = false) const;
    // The entry for a sound from `origin`: the user preset that is that file (-1 if the list no
    // longer has it), a factory sound or a user preset of that name by kind alone, and never an
    // entry for a sound from elsewhere.
    int indexOfOrigin (const juce::String& name, const juce::String& category, const PresetOrigin& origin) const;
    juce::var load (const PresetInfo& info, juce::String& error) const;

    // Where a user preset saved under this name and category goes, worked out the one way that
    // the Save dialog shows it and save() writes it: each cleaned (legalName), then User for a
    // category that cleans to nothing (three spaces, "...", "/"), then spelled as a folder or file
    // already there (matchSpelling). The dialog used to put User in first, so a category of
    // spaces looked like the top folder while the save went into User, over a preset there that
    // the dialog had not said it would replace.
    struct Destination
    {
        juce::String name, category;            // as the file and its folder are (to be) spelled
        juce::File file;                        // invalid when nothing can be saved under these: see error
        juce::String error;
        bool exists = false;                    // something is there under that name already (a file, or a link)
    };
    static Destination destination (const juce::String& name, const juce::String& category);

    // Writes a user preset (the category becomes its sub-folder). Returns the file, or an
    // invalid File with a reason. With `mayReplace`, a preset already at the destination is
    // written over only if it is that very file: the one the person was told would be replaced
    // (an invalid File: none). Another that is there, one that came after the dialog looked, is
    // left as it is and `error` says so.
    juce::File save (const juce::String& name, const juce::String& category, const juce::var& data, juce::String& error,
                     const juce::File* mayReplace = nullptr);
    bool remove (const PresetInfo& info);

    static juce::String fileExtension() { return ".cnopreset"; }
    static juce::String oldFileExtension() { return ".solpreset"; }     // from before the rename: still imports, never written
    static bool isPresetFile (const juce::String& path)
    {
        return path.endsWithIgnoreCase (fileExtension()) || path.endsWithIgnoreCase (oldFileExtension());
    }
    static juce::String legalName (const juce::String& name);
    // A category and name as the folder and the file already in the user folder spell them, where
    // they differ only in capitals or in how an accent is spelled: macOS and Windows take "Pads" to
    // be the folder "pads" (and macOS an accented letter in either of Unicode's spellings to be
    // the same), and the list names a preset after the folder it is in, as it lists it.
    static void matchSpelling (juce::String& name, juce::String& category);

    static constexpr int kMaxUserPresets = 5000;                // a folder with more is read this far
    static constexpr int kMaxEntriesRead = 20000;               // ... and with more files of any kind

    // Whether the folder holds more of the user's sounds than kMaxUserPresets, so that the list
    // leaves some out. (Not how many: for that the whole folder would be read, each time the list
    // is made, which is what the limit is there to spare.)
    bool leavesSoundsOut() const                                { scanOnce(); return moreThanListed.load(); }

private:
    void scanOnce() const;

    mutable juce::Array<PresetInfo> list;
    std::atomic<bool> moreThanListed { false };                 // as the last scan found it
    std::vector<std::pair<juce::File, juce::int64>> foldersRead; // and when each was last changed (folderTime), as the scan found them
    mutable juce::CriticalSection scanLock;
    mutable std::atomic<bool> scanned { false };
    std::atomic<int> listRevision { 0 };
};

} // namespace cnoidal
