// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "FactoryBank.h"

#include "SafeJson.h"

#include <cstring>
#include <limits>

namespace cnoidal
{

namespace
{
    constexpr char kMagic[8] = { 'C', 'N', 'O', 'B', 'A', 'N', 'K', '1' };
    constexpr size_t kMaxUnpacked = 64u << 20;          // a group or the index, unpacked: far beyond any real one

    // The index is the plug-in's own, but it is read through the same parseJson as text from
    // anywhere else, and holds far more names than any sound: ten for each preset (4,991 for the
    // 510 there are now, in objects of ten). The limits for other text would leave the list empty
    // at about 1,600 presets, so it has its own, far beyond any bank there will be.
    constexpr JsonLimits kIndexLimits { kMaxJsonDepth, 1024 * 1024, 16384, 256 * 1024 };

    juce::MemoryBlock unpack (const void* data, size_t size)
    {
        juce::MemoryBlock out;
        juce::GZIPDecompressorInputStream in (new juce::MemoryInputStream (data, size, false), true,
                                              juce::GZIPDecompressorInputStream::zlibFormat);
        char buffer[16384];
        for (;;)
        {
            const int n = in.read (buffer, (int) sizeof (buffer));
            if (n <= 0) break;
            out.append (buffer, (size_t) n);
            if (out.getSize() > kMaxUnpacked) return {};
        }
        return out;
    }

    juce::MemoryBlock pack (const void* data, size_t size)
    {
        juce::MemoryOutputStream out;
        {
            juce::GZIPCompressorOutputStream zip (out, 9);
            zip.write (data, size);
        }
        return out.getMemoryBlock();
    }

    juce::var object()                       { return juce::var (new juce::DynamicObject()); }
    void set (juce::var& o, const char* key, const juce::var& v)   { o.getDynamicObject()->setProperty (key, v); }
}

// ---------------------------------------------------------------------------------------------
juce::String FactoryBank::packShape (const std::vector<float>& shape)
{
    if (shape.empty())
        return {};
    juce::MemoryBlock bytes (shape.size());
    for (size_t i = 0; i < shape.size(); ++i)
        static_cast<juce::int8*> (bytes.getData())[i] = (juce::int8) juce::jlimit (-127, 127, juce::roundToInt (shape[i] * 127.0f));
    return juce::Base64::toBase64 (bytes.getData(), bytes.getSize());
}

std::vector<float> FactoryBank::unpackShape (const juce::String& packed)
{
    juce::MemoryOutputStream bytes;
    if (packed.isEmpty() || ! juce::Base64::convertFromBase64 (bytes, packed) || bytes.getDataSize() > 4096)
        return {};
    std::vector<float> shape (bytes.getDataSize());
    for (size_t i = 0; i < shape.size(); ++i)
        shape[i] = (float) static_cast<const juce::int8*> (bytes.getData())[i] / 127.0f;
    return shape;
}

// ---------------------------------------------------------------------------------------------
juce::MemoryBlock FactoryBank::write (const std::vector<std::pair<Entry, juce::var>>& presets)
{
    juce::Array<juce::var> list, chunkList;
    juce::MemoryOutputStream groups;

    for (size_t first = 0; first < presets.size(); first += kChunk)
    {
        juce::MemoryOutputStream group;
        const size_t last = juce::jmin (presets.size(), first + (size_t) kChunk);
        for (size_t i = first; i < last; ++i)
        {
            const auto& [info, data] = presets[i];
            const juce::String text = juce::JSON::toString (data, true);
            const auto at = group.getDataSize();
            group << text;

            juce::var e = object();
            set (e, "name", info.name);
            set (e, "category", info.category);
            if (info.pack.isNotEmpty())   set (e, "pack", info.pack);
            if (info.author.isNotEmpty()) set (e, "author", info.author);
            if (info.notes.isNotEmpty())  set (e, "notes", info.notes);
            if (! info.tags.isEmpty())
            {
                juce::Array<juce::var> tags;
                for (const auto& t : info.tags) tags.add (t);
                set (e, "tags", tags);
            }
            if (! info.shape.empty())     set (e, "shape", packShape (info.shape));
            set (e, "c", (int) (first / kChunk));
            set (e, "at", (int) at);
            set (e, "len", (int) (group.getDataSize() - at));
            list.add (e);
        }

        const auto packed = pack (group.getData(), group.getDataSize());
        juce::Array<juce::var> where;
        where.add ((int) groups.getDataSize());
        where.add ((int) packed.getSize());
        chunkList.add (where);
        groups.write (packed.getData(), packed.getSize());
    }

    juce::var index = object();
    set (index, "cnobank", 1);
    set (index, "presets", list);
    set (index, "chunks", chunkList);
    const juce::String indexText = juce::JSON::toString (index, true);
    const auto packedIndex = pack (indexText.toRawUTF8(), indexText.getNumBytesAsUTF8());

    juce::MemoryOutputStream file;
    file.write (kMagic, sizeof (kMagic));
    file.writeInt ((int) packedIndex.getSize());            // (little-endian)
    file.write (packedIndex.getData(), packedIndex.getSize());
    file.write (groups.getData(), groups.getDataSize());
    return file.getMemoryBlock();
}

// ---------------------------------------------------------------------------------------------
bool FactoryBank::open (const void* data, size_t size)
{
    entries.clear();
    chunks.clear();
    base = nullptr;
    available = 0;

    const auto* bytes = static_cast<const char*> (data);
    if (data == nullptr || size < sizeof (kMagic) + 4 || std::memcmp (bytes, kMagic, sizeof (kMagic)) != 0)
        return false;
    const auto indexSize = (size_t) juce::ByteOrder::littleEndianInt (bytes + sizeof (kMagic));
    const size_t indexAt = sizeof (kMagic) + 4;
    if (indexSize > size - indexAt)
        return false;

    const auto indexBytes = unpack (bytes + indexAt, indexSize);
    juce::var index;
    if (indexBytes.isEmpty() || parseJson (indexBytes.toString(), index, kMaxUnpacked, kIndexLimits).failed() || ! index.isObject()
        || intFrom (index["cnobank"], 0, 0, 1000) != 1)
        return false;

    base = bytes + indexAt + indexSize;
    available = size - indexAt - indexSize;

    if (auto* list = index["chunks"].getArray())
        for (const auto& c : *list)
        {
            const auto* pair = c.getArray();
            const int offset = pair != nullptr && pair->size() == 2 ? intFrom (pair->getReference (0), -1, -1, std::numeric_limits<int>::max()) : -1;
            const int length = pair != nullptr && pair->size() == 2 ? intFrom (pair->getReference (1), -1, -1, std::numeric_limits<int>::max()) : -1;
            if (offset < 0 || length < 0 || (size_t) offset > available || (size_t) length > available - (size_t) offset)
                return false;
            chunks.emplace_back ((size_t) offset, (size_t) length);
        }

    if (auto* list = index["presets"].getArray())
        for (const auto& p : *list)
        {
            Stored s;
            s.info.name = p["name"].toString();
            s.info.category = p["category"].toString();
            s.info.pack = p["pack"].toString();
            s.info.author = p["author"].toString();
            s.info.notes = p["notes"].toString();
            if (auto* tags = p["tags"].getArray())
                for (const auto& t : *tags)
                    if (t.isString()) s.info.tags.add (t.toString());
            s.info.shape = unpackShape (p["shape"].toString());
            s.chunk = intFrom (p["c"], -1, -1, (int) chunks.size() - 1);
            s.at = intFrom (p["at"], -1, -1, std::numeric_limits<int>::max());
            s.length = intFrom (p["len"], -1, -1, std::numeric_limits<int>::max());
            if (s.info.name.isEmpty() || s.chunk < 0 || s.at < 0 || s.length <= 0)
                continue;
            entries.push_back (std::move (s));
        }
    return true;
}

juce::String FactoryBank::text (int index) const
{
    if (! juce::isPositiveAndBelow (index, size()))
        return {};
    const auto& s = entries[(size_t) index];
    const auto& [offset, length] = chunks[(size_t) s.chunk];
    const auto group = unpack (base + offset, length);
    if ((size_t) s.at + (size_t) s.length > group.getSize())
        return {};
    return juce::String::fromUTF8 (static_cast<const char*> (group.getData()) + s.at, s.length);
}

} // namespace cnoidal
