// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Library.h"

#include "Patch.h"
#include "SafeFile.h"

namespace cnoidal
{

Library& Library::instance()
{
    static Library library;
    return library;
}

Library::Library()
{
    formats.registerBasicFormats();
}

juce::File Library::userRoot()
{
    // CNOIDAL_USER_DIR moves the folder: the tests use it, and so can anyone who keeps their sounds on another disk.
    const juce::String moved = juce::SystemStats::getEnvironmentVariable ("CNOIDAL_USER_DIR", {});
    if (moved.isNotEmpty() && juce::File::isAbsolutePath (moved))
        return juce::File (moved);

   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Cnoidal");
   #else
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Cnoidal");
   #endif
}

// ---------------------------------------------------------------------------------------------
cno::WavetablePtr Library::factoryTable (const juce::String& name)
{
    const juce::ScopedLock sl (lock);
    const juce::String key = "factory:" + name;

    if (auto existing = tables[key].lock())
        return existing;

    const int index = cno::findFactoryTable (name.toStdString());
    if (index < 0)
        return {};

    cno::WavetablePtr table = cno::buildFactoryTable (index);
    ++tablesBuilt;
    tables[key] = table;
    recentTables.push_back (table);
    while (recentTables.size() > 6) recentTables.pop_front();
    return table;
}

cno::SamplePtr Library::factorySample (const juce::String& name)
{
    const int index = cno::findFactorySample (name.toStdString());
    if (index < 0)
        return {};

    cno::SamplePtr sample = cno::buildFactorySample (index);         // has its own cache and lock
    const juce::ScopedLock sl (lock);
    recentSamples.push_back (sample);
    while (recentSamples.size() > 4) recentSamples.pop_front();
    return sample;
}

// ---------------------------------------------------------------------------------------------
int rootNoteFromFileName (const juce::String& fileName)
{
    const juce::String s = fileName.upToLastOccurrenceOf (".", false, false);
    static const int semis[7] = { 9, 11, 0, 2, 4, 5, 7 };          // A B C D E F G
    int found = -1;

    for (int i = 0; i < s.length(); ++i)
    {
        const juce::juce_wchar c = juce::CharacterFunctions::toUpperCase (s[i]);
        if (c < 'A' || c > 'G') continue;
        if (i > 0 && juce::CharacterFunctions::isLetterOrDigit (s[i - 1])) continue;       // must start a word

        int j = i + 1;
        int note = semis[c - 'A'];
        if (j < s.length() && s[j] == '#') { ++note; ++j; }
        else if (j < s.length() && (s[j] == 'b') && j + 1 < s.length() && (juce::CharacterFunctions::isDigit (s[j + 1]) || s[j + 1] == '-')) { --note; ++j; }

        bool negative = false;
        if (j < s.length() && s[j] == '-') { negative = true; ++j; }
        if (j >= s.length() || ! juce::CharacterFunctions::isDigit (s[j])) continue;
        const int octave = (int) (s[j] - '0') * (negative ? -1 : 1);
        if (j + 1 < s.length() && juce::CharacterFunctions::isLetterOrDigit (s[j + 1])) continue;   // must end the word

        const int midi = 12 * (octave + 2) + note;                  // C3 is note 60, as on the keyboard and in the ROOT box
        if (midi >= 0 && midi <= 127) found = midi;                 // the last match wins
    }
    return found;
}

// A header can claim any number of channels, and JUCE's WAV and AIFF readers work through a file
// in pieces of 5760 bytes: with a frame larger than that a piece holds no frames, and the read
// never ends. No real file comes near this many.
static bool channelsCanBeRead (const juce::AudioFormatReader& reader) noexcept
{
    return reader.numChannels >= 1 && reader.numChannels <= 64;
}

// JUCE's WAV and AIFF readers turn 8, 16, 24 and 32 bits a sample into numbers. Any other depth a
// header names (12 and 20 bits are seen in the wild) they do not read at all, and still say the
// read worked: what comes back is whatever was in the memory before.
static bool depthCanBeRead (const juce::AudioFormatReader& reader) noexcept
{
    const bool plainNumbers = reader.getFormatName() == "WAV file" || reader.getFormatName() == "AIFF file";
    const auto bits = reader.bitsPerSample;
    return ! plainNumbers || bits == 8 || bits == 16 || bits == 24 || bits == 32;
}

cno::SamplePtr Library::sampleFromFile (const juce::File& file, juce::String& error)
{
    if (! file.existsAsFile())
    {
        error = "File not found: " + file.getFileName();
        return {};
    }
    if (! isPlainFile (file))                       // (a device or a pipe: reading it may never end, or never begin)
    {
        error = "Could not read " + file.getFileName();
        return {};
    }

    const juce::String key = "file:" + file.getFullPathName() + "@" + juce::String (file.getLastModificationTime().toMilliseconds());
    {
        const juce::ScopedLock sl (lock);
        if (auto existing = samples[key].lock())
            return existing;
    }

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0 || ! channelsCanBeRead (*reader))
    {
        error = "Could not read " + file.getFileName();
        return {};
    }
    if (! depthCanBeRead (*reader))
    {
        error = file.getFileName() + " has " + juce::String (reader->bitsPerSample) + " bits a sample, which Cnoidal cannot read: use 16, 24 or 32";
        return {};
    }

    // The length and the rate are whatever the file's header says, and a header can say anything:
    // a few bytes can claim hours of audio at any rate. Memory is reserved for what can be there.
    if (! (reader->sampleRate >= kMinSampleRate && reader->sampleRate <= kMaxSampleRate))
    {
        error = file.getFileName() + " has a sample rate that cannot be used";
        return {};
    }
    juce::int64 frames = juce::jmin (reader->lengthInSamples, (juce::int64) (kMaxSampleSeconds * reader->sampleRate), kMaxSampleFrames);
    const bool plainNumbers = reader->getFormatName() == "WAV file" || reader->getFormatName() == "AIFF file";
    if (plainNumbers && reader->bitsPerSample >= 8)                  // not packed: so many bytes hold so many frames, and no more
        frames = juce::jmin (frames, file.getSize() / ((juce::int64) reader->numChannels * (juce::int64) (reader->bitsPerSample / 8)));
    else
        // Packed (FLAC, Ogg, MP3): even silence takes some bytes, a few hundred frames to the byte
        // at the very most. A file of a few hundred bytes that claimed hours used to be given the
        // full 90 seconds, a buffer of over a hundred megabytes, filled with nothing.
        frames = juce::jmin (frames, file.getSize() * (juce::int64) kMaxFramesPerPackedByte);
    if (frames <= 0)
    {
        error = "Could not read " + file.getFileName();
        return {};
    }

    const int numFrames = (int) frames;
    const int numChannels = juce::jmin (2, (int) reader->numChannels);
    juce::AudioBuffer<float> buffer (numChannels, numFrames);
    buffer.clear();                                             // (what a short or odd file leaves unread is silence)
    if (! reader->read (&buffer, 0, numFrames, 0, true, numChannels > 1))
    {
        error = "Could not read " + file.getFileName();
        return {};
    }

    auto sample = cno::SampleData::create (file.getFileNameWithoutExtension().toStdString(),
                                           ("file:" + file.getFullPathName()).toStdString(), reader->sampleRate,
                                           buffer.getReadPointer (0), numChannels > 1 ? buffer.getReadPointer (1) : nullptr, numFrames);

    // root note: the sampler chunk if the file has one, otherwise a note name in the file name
    int root = -1;
    const juce::String unity = reader->metadataValues.getValue ("MidiUnityNote", {});
    if (unity.isNotEmpty() && reader->metadataValues.getValue ("NumSampleLoops", "0").getIntValue() >= 0)
        root = unity.getIntValue();
    const int named = rootNoteFromFileName (file.getFileName());
    if (named >= 0) root = named;
    sample->rootNote = (float) (root >= 0 && root <= 127 ? root : 60);
    sample->loopable = numFrames > (int) (reader->sampleRate * 1.5) || reader->metadataValues.getValue ("NumSampleLoops", "0").getIntValue() > 0;

    const juce::ScopedLock sl (lock);
    samples[key] = sample;
    recentSamples.push_back (sample);
    while (recentSamples.size() > 4) recentSamples.pop_front();
    return sample;
}

// Serum-style wavetable files carry a "clm " chunk whose text starts "<!>2048": the frame length.
static int wavetableFrameLength (const juce::File& file)
{
    juce::FileInputStream in (file);
    if (! in.openedOk() || in.getTotalLength() < 12)
        return 0;

    char id[4];
    if (in.read (id, 4) != 4 || std::memcmp (id, "RIFF", 4) != 0) return 0;
    in.readInt();
    if (in.read (id, 4) != 4 || std::memcmp (id, "WAVE", 4) != 0) return 0;

    while (in.getPosition() + 8 <= in.getTotalLength())
    {
        if (in.read (id, 4) != 4) break;
        const juce::uint32 size = (juce::uint32) in.readInt();
        const juce::int64 next = in.getPosition() + (juce::int64) size + (size & 1u);
        if (std::memcmp (id, "clm ", 4) == 0)
        {
            char text[16] {};
            in.read (text, (int) juce::jmin<juce::uint32> (size, 15));
            const juce::String s (text);
            if (s.startsWith ("<!>"))
            {
                const int length = s.substring (3).getIntValue();
                return (length >= 16 && length <= 65536) ? length : 0;
            }
            return 0;
        }
        if (! in.setPosition (next)) break;
    }
    return 0;
}

cno::WavetablePtr Library::tableFromFile (const juce::File& file, juce::String& error)
{
    if (! file.existsAsFile())
    {
        error = "File not found: " + file.getFileName();
        return {};
    }
    if (! isPlainFile (file))
    {
        error = "Could not read " + file.getFileName();
        return {};
    }

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 16 || ! channelsCanBeRead (*reader))
    {
        error = "Could not read " + file.getFileName();
        return {};
    }
    if (! depthCanBeRead (*reader))
    {
        error = file.getFileName() + " has " + juce::String (reader->bitsPerSample) + " bits a sample, which Cnoidal cannot read: use 16, 24 or 32";
        return {};
    }

    const int maxSamples = cno::Wavetable::kMaxFrames * 4096;
    const int numSamples = (int) juce::jmin<juce::int64> (reader->lengthInSamples, maxSamples);
    juce::AudioBuffer<float> buffer (1, numSamples);
    buffer.clear();
    if (! reader->read (&buffer, 0, numSamples, 0, true, false))
    {
        error = "Could not read " + file.getFileName();
        return {};
    }

    auto table = cno::Wavetable::fromAudio (file.getFileNameWithoutExtension().toStdString(), buffer.getReadPointer (0),
                                            numSamples, wavetableFrameLength (file));
    if (table == nullptr || table->numFrames() < 1)
    {
        error = "No usable wavetable frames in " + file.getFileName();
        return {};
    }
    return table;
}

// The bytes of `source` as `target`, by way of a hidden file beside it that takes the name only
// once all of it is there: a copy that fails, or is stopped because the plug-in is closing, leaves
// nothing behind. No more than maxBytes is copied (the file may have grown since it was checked).
static bool stopping()
{
    auto* job = juce::ThreadPoolJob::getCurrentThreadPoolJob();
    return (job != nullptr && job->shouldExit()) || juce::Thread::currentThreadShouldExit();
}

static bool copyWhole (const juce::File& source, const juce::File& target, juce::int64 maxBytes)
{
    juce::FileInputStream in (source);
    if (! in.openedOk())
        return false;
    const juce::File temp = target.getParentDirectory().getNonexistentChildFile (".importing", ".tmp", false);
    bool ok = false;
    {
        juce::FileOutputStream out (temp);
        if (out.openedOk())
        {
            constexpr int chunk = 1 << 16;
            juce::HeapBlock<char> buffer (chunk);
            juce::int64 copied = 0;
            ok = true;
            while (ok && ! in.isExhausted())
            {
                const int n = in.read (buffer, chunk);
                copied += n;
                ok = n > 0 && copied <= maxBytes && out.write (buffer, (size_t) n) && ! stopping();
            }
            out.flush();
            ok = ok && in.getStatus().wasOk() && out.getStatus().wasOk();
        }
    }
    ok = ok && ! target.exists() && temp.moveFileTo (target);
    if (! ok)
        temp.deleteFile();
    return ok;
}

// A file's name as the name of its copy in one of the user's folders. One that starts with "~" is
// a place in somebody's home folder to juce::File::getChildFile, not a file in the folder: the
// copy went to the wrong place, or nowhere. It gets a "-" there instead.
static juce::String nameForCopy (const juce::String& fileName)
{
    return fileName.startsWithChar ('~') ? "-" + fileName.substring (1) : fileName;
}

Library::ImportedTable Library::importTableFile (const juce::File& file)
{
    ImportedTable result;
    if (! file.exists())
    {
        result.error = "File not found: " + file.getFileName();
        return result;
    }
    if (! isPlainFile (file))                       // (a folder, or a pipe whose reading would never end)
    {
        result.error = "Could not read " + file.getFileName();
        return result;
    }
    if (file.getSize() > kMaxTableFileBytes)
    {
        result.error = file.getFileName() + " is too large for a wavetable: Cnoidal takes files of up to "
                     + juce::String (kMaxTableFileBytes / (1024 * 1024)) + " MB";
        return result;
    }
    result.table = tableFromFile (file, result.error);
    if (result.table == nullptr)
    {
        if (result.error.isEmpty())
            result.error = "Could not read " + file.getFileName();
        return result;
    }

    // only a file that was taken is kept, so that the list never offers one that fails
    const juce::File folder = wavetableDir();
    if (! file.isAChildOf (folder) && folder.createDirectory().wasOk())
    {
        const juce::File copy = folder.getChildFile (nameForCopy (file.getFileName()));
        if (! copy.exists() && copyWhole (file, copy, kMaxTableFileBytes))
            result.kept = copy;
    }
    return result;
}

// =============================================================================================
juce::String Library::sampleReference (const juce::File& file)
{
    const juce::File folder = sampleDir();
    if (! file.isAChildOf (folder))
        return {};
   #if JUCE_WINDOWS
    return "sample:" + file.getRelativePathFrom (folder).replaceCharacter ('\\', '/');
   #else
    return "sample:" + file.getRelativePathFrom (folder);         // (a backslash is part of a name here, not a separator)
   #endif
}

juce::File Library::sampleFile (const juce::String& reference, juce::String& why)
{
    const juce::File folder = sampleDir();
    juce::File file;
    if (reference.startsWith ("sample:"))
    {
        const juce::String path = reference.substring (7);
        juce::StringArray parts;
        parts.addTokens (path, "/", {});
        const bool tidy = path.isNotEmpty() && ! path.startsWithChar ('/') && ! path.startsWithChar ('~') && ! path.containsAnyOf ("\\:")
                       && ! parts.contains ("..") && ! parts.contains (".") && ! parts.contains ({});
        if (tidy)
            file = folder.getChildFile (path);
    }
    else if (reference.startsWith ("file:") && juce::File::isAbsolutePath (reference.substring (5)) && ! reference.substring (5).startsWithChar ('~'))
        file = juce::File (reference.substring (5));

    if (file == juce::File() || ! file.isAChildOf (folder))
    {
        why = "it is not in your samples folder";
        return {};
    }
    return file;
}

// The part of a sound file that is used, as a WAV file with its root note: 24 bits, or 32-bit
// floats if it goes over full scale.
static bool writeUsedPart (const cno::SampleData& s, const juce::File& file)
{
    std::unique_ptr<juce::OutputStream> out (file.createOutputStream());
    if (out == nullptr || s.numFrames <= 0)
        return false;
    float peak = 0.0f;
    for (int c = 0; c < s.numChannels; ++c)
        peak = juce::jmax (peak, juce::FloatVectorOperations::findMaximum (s.data (c), s.numFrames),
                           -juce::FloatVectorOperations::findMinimum (s.data (c), s.numFrames));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions{}.withSampleRate (s.sampleRate)
                                                         .withNumChannels (s.numChannels)
                                                         .withBitsPerSample (peak > 1.0f ? 32 : 24)
                                                         .withMetadata ("MidiUnityNote", juce::String (juce::roundToInt (s.rootNote)))
                                                         .withMetadata ("NumSampleLoops", "0");
    auto writer = wav.createWriterFor (out, options);
    if (writer == nullptr)
        return false;
    const float* channels[2] = { s.data (0), s.data (1) };
    return writer->writeFromFloatArrays (channels, s.numChannels, s.numFrames);
}

juce::File Library::keepSample (const juce::File& linked, juce::String& error, const cno::SampleData* used)
{
    const juce::File folder = sampleDir();
    // a file in the folder already is used where it is, if a sound can name it there
    if (linked.isAChildOf (folder))
    {
        juce::String why;
        if (sampleFile (sampleReference (linked), why) == linked)
            return linked;
    }
    // what a link points to is kept, not the link (that would still need the file outside)
    juce::File source = linked;
    for (int hops = 0; source.isSymbolicLink() && hops < 8; ++hops)
        source = source.getLinkedTarget();
    if (! source.existsAsFile())
    {
        error = "File not found: " + source.getFileName();
        return {};
    }
    if (! isPlainFile (source))
    {
        error = "Could not read " + source.getFileName();
        return {};
    }
    if (folder.createDirectory().failed())
    {
        error = "Could not create the folder " + folder.getFullPathName();
        return {};
    }

    // A big file is not copied whole, on the thread that draws the window: what is used of it
    // (the first 90 seconds at most) is kept, as a WAV file of the same name.
    juce::File made;
    if (used != nullptr && source.getSize() > kMaxCopyBytes)
    {
        made = folder.getNonexistentChildFile (".keeping", ".wav", false);
        if (! writeUsedPart (*used, made))
        {
            made.deleteFile();
            error = "Could not write " + source.getFileNameWithoutExtension() + ".wav into " + folder.getFullPathName();
            return {};
        }
    }
    const juce::File& content = made != juce::File() ? made : source;
    const juce::String extension = made != juce::File() ? juce::String (".wav") : source.getFileExtension();

    // "Kick.wav", or "Kick 2.wav" if a different Kick.wav is there already. A ':' or '\' cannot be
    // in a sound's name for a sample ("Kick 12/8" as the Finder shows it is "Kick 12:8"), so the
    // copy has a '-' for each: it used to be kept, and then could not be used. (The same for a
    // '~' at the start: see nameForCopy.)
    const juce::String base = nameForCopy (linked.getFileNameWithoutExtension().replaceCharacters (":\\", "--"));
    juce::File target = folder.getChildFile (base + extension);
    for (int n = 2; target.exists() && ! target.hasIdenticalContentTo (content); ++n)
    {
        if (n > 999)
        {
            made.deleteFile();
            error = "Could not find a name for " + source.getFileName() + " in " + folder.getFullPathName();
            return {};
        }
        target = folder.getChildFile (base + " " + juce::String (n) + extension);
    }
    const bool kept = target.exists() || (made != juce::File() ? made.moveFileTo (target) : source.copyFileTo (target));
    if (made != juce::File())
        made.deleteFile();                                      // (an identical one was there already)
    if (! kept)
    {
        target.deleteFile();
        error = "Could not copy " + source.getFileName() + " into " + folder.getFullPathName();
        return {};
    }
    return target;
}

std::shared_ptr<const cno::Resources> resolveResources (const Patch& p, juce::String* missingOut)
{
    auto& library = Library::instance();
    auto res = std::make_shared<cno::Resources>();

    for (int o = 0; o < cno::kNumOscs; ++o)
    {
        // wavetable: one that came with the patch, or one of ours; never nothing
        cno::WavetablePtr table;
        const juce::String& t = p.osc[o].table;
        if (t.startsWith ("user:"))
        {
            const auto it = p.userTables.find (t.substring (5));
            if (it != p.userTables.end()) table = it->second;
        }
        else if (t.startsWith ("factory:"))
            table = library.factoryTable (t.substring (8));
        if (table == nullptr)
            table = library.factoryTable ("Basic Shapes");
        res->table[o] = table;

        // sample: a file that has gone missing leaves the oscillator silent, and the editor says why
        cno::SamplePtr sample;
        juce::String problem;
        const juce::String& s = p.osc[o].sample;
        if (s.startsWith ("sample:") || s.startsWith ("file:"))
        {
            // only ever a file in the user's samples folder: anything else is missing, until it is found again
            juce::String why, error;
            const juce::File file = Library::sampleFile (s, why);
            if (file != juce::File())
                sample = library.sampleFromFile (file, error);
            if (sample == nullptr)
                problem = s.fromFirstOccurrenceOf (":", false, false).fromLastOccurrenceOf ("/", false, false).fromLastOccurrenceOf ("\\", false, false);
        }
        else if (s.startsWith ("factory:"))
            sample = library.factorySample (s.substring (8));
        if (sample == nullptr && problem.isEmpty())
            sample = library.factorySample ("Analog Strings");
        res->sample[o] = sample;

        if (missingOut != nullptr)
            missingOut[o] = problem;
    }
    return res;
}

void pruneUserTables (Patch& p)
{
    for (auto it = p.userTables.begin(); it != p.userTables.end();)
    {
        bool used = false;
        for (const auto& o : p.osc) used = used || o.table == "user:" + it->first;
        it = used ? std::next (it) : p.userTables.erase (it);
    }
}

} // namespace cnoidal
