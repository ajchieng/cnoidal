// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - wavetable and sample library. One cache per process, shared by every instance of
// the plug-in, so a session with ten of them holds each table and sample only once.
#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include "Engine/Engine.h"
#include "Engine/TextureFactory.h"
#include "Engine/WavetableFactory.h"

#include <deque>
#include <map>

namespace cnoidal
{

class Library
{
public:
    static Library& instance();

    cno::WavetablePtr factoryTable (const juce::String& name);          // null if there is no such table
    int factoryTablesBuilt() const noexcept { return tablesBuilt.load(); }   // so far, in this process (for the tests)
    cno::SamplePtr    factorySample (const juce::String& name);
    cno::SamplePtr    sampleFromFile (const juce::File& file, juce::String& error);
    cno::WavetablePtr tableFromFile (const juce::File& file, juce::String& error);

    // Where user content lives: ~/Music/Cnoidal on macOS, Documents/Cnoidal elsewhere.
    static juce::File userRoot();
    static juce::File presetDir()     { return userRoot().getChildFile ("Presets"); }
    static juce::File wavetableDir()  { return userRoot().getChildFile ("Wavetables"); }
    static juce::File sampleDir()     { return userRoot().getChildFile ("Samples"); }

    juce::String audioFileWildcard()  { return formats.getWildcardForAllFormats(); }

    // Samples of the user's own live in sampleDir(), and a sound names one by where it is in that
    // folder: "sample:Drums/Kick C1.wav". A sound from somewhere else can therefore not make the
    // synth open just any file on the computer (or on a server), and does not carry the name of
    // the folder it was made in.
    //
    // sampleReference: the reference for a file in that folder, or empty for one outside it.
    // sampleFile: the file a reference names, if it is in that folder; otherwise an invalid File,
    // and `why` says what is wrong. An old reference by full path ("file:/...") is taken if the
    // path is in that folder.
    // keepSample: the file in that folder to use for `source`: source itself if it is already
    // there, otherwise a copy (an identical copy already there is used again). A file bigger than
    // kMaxCopyBytes is not copied: `used`, what was read of it, is written as a WAV file instead.
    // Invalid on failure.
    static juce::String sampleReference (const juce::File& file);
    static juce::File   sampleFile (const juce::String& reference, juce::String& why);
    static juce::File   keepSample (const juce::File& source, juce::String& error, const cno::SampleData* used = nullptr);
    static constexpr juce::int64 kMaxCopyBytes = 32 * 1024 * 1024;

    // A wavetable file the user imports: checked, read, and then kept in wavetableDir() so that it
    // is in the list next time (unless it is in that folder already, or a file of its name is).
    // Refused before anything is copied: what is not a plain file (a folder, or a device or a pipe
    // with an audio file's name), a file over kMaxTableFileBytes, and one that does not read as a
    // wavetable. Nothing is left in the folder when it is refused or the copy fails; a copy that
    // fails does not stop the import (the table goes into the sound either way). It reads and
    // copies the file, so it belongs off the message thread.
    struct ImportedTable
    {
        cno::WavetablePtr table;    // null if the file was refused
        juce::String error;         // why it was
        juce::File kept;            // the copy in wavetableDir(), if one was made
    };
    ImportedTable importTableFile (const juce::File& file);
    // A table uses 256 x 4096 samples a channel at most: 8 MB of 32-bit stereo. This leaves room
    // for files with other chunks in them, and keeps a slip of the file chooser from copying gigabytes.
    static constexpr juce::int64 kMaxTableFileBytes = 32 * 1024 * 1024;

    // What a sound file may be: its header is not believed beyond these.
    static constexpr double kMaxSampleSeconds = 90.0;
    static constexpr double kMinSampleRate = 1000.0, kMaxSampleRate = 768000.0;
    static constexpr juce::int64 kMaxSampleFrames = (juce::int64) (kMaxSampleSeconds * 192000.0);
    static constexpr int kMaxFramesPerPackedByte = 4096;          // a FLAC, Ogg or MP3 file is read no further than this many frames a byte

private:
    Library();

    juce::CriticalSection lock;
    juce::AudioFormatManager formats;
    std::map<juce::String, std::weak_ptr<const cno::Wavetable>> tables;
    std::map<juce::String, std::weak_ptr<const cno::SampleData>> samples;
    std::deque<cno::WavetablePtr> recentTables;       // keeps the last few tables alive so browsing stays instant
    std::atomic<int> tablesBuilt { 0 };
    std::deque<cno::SamplePtr>    recentSamples;
};

// Note name in a file name ("Pad C3.wav", "bass_F#1.aif") as a MIDI note, or -1. C3 is note 60,
// the same naming the interface uses.
int rootNoteFromFileName (const juce::String& fileName);

struct Patch;

// The wavetables and samples a patch names, looked up in the library (that can take a moment: a
// sample may have to be read from disk). An oscillator always gets a wavetable; a sample file that
// has gone missing leaves it without one, and `missingOut` (one string per oscillator, when
// given) says which file that was. Safe on any thread.
std::shared_ptr<const cno::Resources> resolveResources (const Patch& patch, juce::String* missingOut);

// Imported wavetables that no oscillator uses any more are dropped (each one is megabytes).
void pruneUserTables (Patch& patch);

} // namespace cnoidal
