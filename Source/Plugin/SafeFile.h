// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - writing a file whole, or not at all; and telling a file from a device or a pipe.
//
// JUCE's File::replaceWithText and replaceWithData write to a temporary file and then move it
// over the target, but they do not look at whether the writing worked: on a full disk a truncated
// file replaces a good one (a preset cut short, a settings file that then reads as damaged and
// takes every other setting with it when it is next written). This checks every write and the
// flush, and leaves the old file as it was if anything failed.
#pragma once

#include <juce_core/juce_core.h>

#include <cstring>
#if ! JUCE_WINDOWS
 #include <sys/stat.h>
#endif

namespace cnoidal
{

// A file that holds what its size says: a regular file, or a link to one. A device or a pipe given
// a preset's or a sample's name has a size of 0, so no size limit stops it, and reading it may never
// end (a link to /dev/zero) or never begin (a pipe nobody writes to: even opening it waits). Nothing
// the user can put in a folder is read before it has passed here.
inline bool isPlainFile (const juce::File& file)
{
   #if JUCE_WINDOWS
    return file.existsAsFile();
   #else
    struct stat info;
    return ::stat (file.getFullPathName().toRawUTF8(), &info) == 0 && S_ISREG (info.st_mode);
   #endif
}

// A link is written through, to the file it points to: a preset kept in a synced folder and
// linked into the presets folder, a settings file linked from somewhere else. (The new file used to
// take the link's place, so the save said it had worked, the file the link pointed to kept the old
// text, and the link was gone.) The temporary file is made beside that file, so the last step is a
// rename within its folder. A chain of more than eight links is not followed to its end, and not
// written.
//
// Only to a plain file that is there already, though: a link to nothing, or to anything else, is
// not written through. (Every link was. A link is something another person can put in a folder,
// in a pack of presets say, and saving over one that pointed to no file made that file, wherever
// the link said.) Whether the file there is of the kind being written is for the caller to look
// at first, where it matters: see PresetManager::save.
inline bool replaceFileSafely (const juce::File& target, const void* data, size_t size)
{
    juce::File file = target;
    for (int hops = 0; file.isSymbolicLink(); ++hops)
    {
        if (hops == 8)
            return false;
        file = file.getLinkedTarget();
    }
    if (target.isSymbolicLink() && ! isPlainFile (file))
        return false;

    juce::TemporaryFile temp (file, juce::TemporaryFile::useHiddenFile);
    {
        juce::FileOutputStream out (temp.getFile());
        if (! out.openedOk())
            return false;
        if (size > 0 && ! out.write (data, size))
            return false;
        out.flush();
        if (out.getStatus().failed())
            return false;
    }
    if (temp.getFile().getSize() != (juce::int64) size)            // (whatever the stream said, the file has to hold it all)
        return false;
    return temp.overwriteTargetFileWithTemporary();
}

inline bool replaceFileSafely (const juce::File& target, const juce::String& text)
{
    const char* utf8 = text.toRawUTF8();
    return replaceFileSafely (target, utf8, std::strlen (utf8));
}

} // namespace cnoidal
