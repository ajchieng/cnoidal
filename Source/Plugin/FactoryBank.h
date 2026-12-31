// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the factory bank as one compressed file (Assets/Bank/factory.cnobank), which is what the
// plug-in carries in place of a file per preset.
//
// An index (name, category, pack, tags, notes, author and a small picture of each sound) is read
// once and is all the preset list and the browser need; the presets themselves are packed in
// groups of kChunk, so loading one unpacks only its own group. `CnoidalTool presets` writes the
// file beside Assets/Presets, which keeps a readable .cnopreset of every sound for review.
//
// Layout: "CNOBANK1", the index's packed length (4 bytes, little-endian), the index (zlib of
// JSON), then the groups (zlib of each group's presets, one after another, as compact JSON).
#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace cnoidal
{

class FactoryBank
{
public:
    struct Entry
    {
        juce::String name, category, pack, author, notes;
        juce::StringArray tags;
        std::vector<float> shape;           // oscillator A's wave, kShapePoints values (-1..1); empty for a sample or grains
    };

    static constexpr int kChunk = 16;
    static constexpr int kShapePoints = 96;

    // Reads a bank held in memory that lives as long as this object (the plug-in's embedded copy).
    // False, with the bank left empty, when the data is not a bank this version can read.
    bool open (const void* data, size_t size);

    int size() const noexcept                                  { return (int) entries.size(); }
    const Entry& entry (int index) const                       { return entries[(size_t) index].info; }

    // One preset's JSON text; empty if it cannot be unpacked.
    juce::String text (int index) const;

    // ---- for CnoidalTool --------------------------------------------------------------------
    // Packs `presets` (each with its entry and its JSON) into a bank file's bytes.
    static juce::MemoryBlock write (const std::vector<std::pair<Entry, juce::var>>& presets);

    // The packed form of a picture, and back: one signed byte a point.
    static juce::String packShape (const std::vector<float>& shape);
    static std::vector<float> unpackShape (const juce::String& packed);

private:
    struct Stored
    {
        Entry info;
        int chunk = 0, at = 0, length = 0;
    };

    const char* base = nullptr;             // the first group
    size_t available = 0;                   // bytes from base to the end of the data
    std::vector<Stored> entries;
    std::vector<std::pair<size_t, size_t>> chunks;     // offset from base, length
};

} // namespace cnoidal
