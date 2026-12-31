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

inline bool replaceFileSafely (const juce::File& target, const void* data, size_t size)
{
    juce::TemporaryFile temp (target, juce::TemporaryFile::useHiddenFile);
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
