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
    cno::SamplePtr    factorySample (const juce::String& name);
    cno::SamplePtr    sampleFromFile (const juce::File& file, juce::String& error);
    cno::WavetablePtr tableFromFile (const juce::File& file, juce::String& error);

    // Where user content lives: ~/Music/Cnoidal on macOS, Documents/Cnoidal elsewhere.
    static juce::File userRoot();
    static juce::File presetDir()     { return userRoot().getChildFile ("Presets"); }
    static juce::File wavetableDir()  { return userRoot().getChildFile ("Wavetables"); }
    static juce::File sampleDir()     { return userRoot().getChildFile ("Samples"); }

    juce::String audioFileWildcard()  { return formats.getWildcardForAllFormats(); }

    // What a sound file may be: its header is not believed beyond these.
    static constexpr double kMaxSampleSeconds = 90.0;
    static constexpr double kMinSampleRate = 1000.0, kMaxSampleRate = 768000.0;
    static constexpr juce::int64 kMaxSampleFrames = (juce::int64) (kMaxSampleSeconds * 192000.0);

private:
    Library();

    juce::CriticalSection lock;
    juce::AudioFormatManager formats;
    std::map<juce::String, std::weak_ptr<const cno::Wavetable>> tables;
    std::map<juce::String, std::weak_ptr<const cno::SampleData>> samples;
    std::deque<cno::WavetablePtr> recentTables;       // keeps the last few tables alive so browsing stays instant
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
