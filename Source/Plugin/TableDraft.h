// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - a wavetable while it is being edited: plain frames that can be drawn on, reshaped
// and reordered, turned into a playable table and written out as a file. No user interface in
// here; the wavetable editor (Source/UI) is the front of it.
#pragma once

#include <juce_core/juce_core.h>

#include "Engine/Wavetable.h"

namespace cnoidal
{

class TableDraft
{
public:
    static constexpr int kFrameSize = cno::Wavetable::kFrameSize;
    static constexpr int kMaxFrames = cno::Wavetable::kMaxFrames;
    static constexpr int kNumBars = 64;                     // the harmonics the editor shows as bars

    TableDraft();                                           // one frame: a sine
    explicit TableDraft (const cno::Wavetable& table);

    int numFrames() const noexcept                          { return frames; }
    const float* frame (int f) const noexcept               { return data.data() + (size_t) limited (f) * kFrameSize; }
    bool operator== (const TableDraft& other) const noexcept { return frames == other.frames && data == other.data; }
    bool operator!= (const TableDraft& other) const noexcept { return ! (*this == other); }

    // ---- one frame ----
    void setShape (int f, cno::wave::Shape shape);

    // A pen stroke from one point to the next. x runs 0..1 across the cycle, y from -1 to 1.
    void draw (int f, float x0, float y0, float x1, float y1);
    // The same, in steps: the cycle is cut into `steps` equal parts and the one under x is set.
    void drawStep (int f, float x, float y, int steps);

    void harmonics (int f, float* levels) const;            // kNumBars amplitudes, harmonic 1 first
    void setHarmonic (int f, int harmonic, float level);    // harmonic counts from 1
    void normalise (int f);
    void smooth (int f);
    void invert (int f);
    void reverse (int f);

    // ---- frames ----
    bool duplicateFrame (int f);                            // the copy goes right after; false when the table is full
    bool removeFrame (int f);                               // false when it is the only one
    bool moveFrame (int from, int to);
    // Spreads the frames there are over `count` frames, filling in the ones between.
    bool morph (int count, bool spectral);

    // ---- out ----
    // The whole table is brought to full level, as imported tables are: how tall the frames were
    // drawn does not matter, only their shape and their level next to each other.
    cno::WavetablePtr build (const juce::String& name) const;
    cno::WavetablePtr buildFrame (int f, const juce::String& name) const;      // one frame on its own, to listen to

    // A 32-bit WAV file of 2048 samples a frame, the form other wavetable synths read too.
    // Returns an error message, or an empty string.
    juce::String writeWav (const juce::File& file) const;

private:
    int limited (int f) const noexcept                      { return juce::jlimit (0, frames - 1, f); }
    float* edit (int f) noexcept                            { return data.data() + (size_t) limited (f) * kFrameSize; }

    std::vector<float> data;                                // frames * kFrameSize
    int frames = 1;
};

// The wavetable editor's work, kept by the processor while no window shows it: a drawing that
// was not applied is not thrown away when the plug-in's window is closed (most hosts delete the
// window then). Kept in memory only, not in the project.
struct TableEditorState
{
    struct Step { TableDraft draft; int frame = 0; };

    int osc = 0, frame = 0, hear = 0;
    juce::String tableAtOpen, name;                         // what the oscillator played when it opened; the name typed
    TableDraft draft, original;
    std::vector<Step> undo, redo;
};

} // namespace cnoidal
