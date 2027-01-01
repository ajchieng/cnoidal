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
    juce::var load (const PresetInfo& info, juce::String& error) const;

    // Writes a user preset (the category becomes its sub-folder). Returns the file, or an
    // invalid File with a reason.
    juce::File save (const juce::String& name, const juce::String& category, const juce::var& data, juce::String& error);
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
