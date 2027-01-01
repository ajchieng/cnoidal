// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - reading values the plug-in did not write itself: a preset or project from somewhere
// else, a settings file edited by hand, a reply from the model.
#pragma once

#include <juce_core/juce_core.h>

#include "SafeFile.h"

#include <cmath>
#include <string>
#include <vector>

namespace cnoidal
{

// A number from such a value, held to a range. Anything that is not a finite number gives the
// fallback: JUCE turns the text "nan" or "inf" into exactly that when asked for a number, and no
// range check stops a NaN, because every comparison with one is false.
inline double numberFrom (const juce::var& v, double fallback, double lowest, double highest)
{
    if (! (v.isInt() || v.isInt64() || v.isDouble() || v.isBool() || v.isString()))
        return fallback;
    const double d = (double) v;
    return std::isfinite (d) ? juce::jlimit (lowest, highest, d) : fallback;
}

inline bool isFiniteNumber (const juce::var& v)
{
    return (v.isInt() || v.isInt64() || v.isDouble() || v.isBool() || v.isString()) && std::isfinite ((double) v);
}

// The same for a whole number. (Converting a number far outside an int's range straight to an int
// is undefined, so it goes through the range first.)
inline int intFrom (const juce::var& v, int fallback, int lowest, int highest)
{
    return (int) std::lround (numberFrom (v, (double) fallback, (double) lowest, (double) highest));
}

// ---------------------------------------------------------------------------------------------
// JUCE's JSON reader calls itself once for every level of nesting and has no limit, so a text of
// nothing but "[[[[..." overflows the stack of whichever thread reads it (a host's loading thread
// may have very little). And it builds a value of 16 bytes or more for every two characters of
// "[],[],..." in arrays that double as they grow: a project chunk of 62 KB, unpacked to 62 MB of
// that, took 2 GB. Everything the plug-in did not write itself is therefore read through
// parseJson, which looks at the length, the depth and the number of values first.
//
// It also counts the names in objects ("name": value). JUCE looks each new one up among those the
// object already holds, one by one, and puts every name it has not seen into one sorted list for
// the whole process: both take time that grows with the square of the count. A preset of 2.6 MB
// that was nothing but 198,000 made-up names among the parameters took 26 seconds to read, with
// the host stopped, though it was within every other limit.
constexpr int kMaxJsonDepth = 64;                                   // a patch goes five levels deep
constexpr int kMaxJsonValues = 200000;                              // a patch has about 600
constexpr int kMaxJsonObjectMembers = 4096;                         // in one object: a patch's parameters are about 440
constexpr int kMaxJsonMembers = 16384;                              // in all of them: a preset has about 500, a session with A and B about 1,100

struct JsonLimits
{
    int depth = kMaxJsonDepth;
    int values = kMaxJsonValues;
    int objectMembers = kMaxJsonObjectMembers;
    int members = kMaxJsonMembers;
};

constexpr size_t kMaxStateBytes    = 16u * 1024u * 1024u;           // a project's state, unpacked
constexpr size_t kMaxPresetBytes   = 8u * 1024u * 1024u;            // a preset file (three full wavetables come to about 5 MB)
constexpr size_t kMaxSettingsBytes = 4u * 1024u * 1024u;            // the settings file
constexpr size_t kMaxReplyBytes    = 1024u * 1024u;                 // anything the model server sends

// Whether the text can be read: nothing in it nested more than `limits.depth` deep, no more than
// about `limits.values` values (every opening bracket and every comma is counted), and no more
// than `limits.objectMembers` names in any one object nor `limits.members` in all of them (every
// colon is counted: JUCE takes one only after a name). Strings are skipped the way JUCE's reader
// skips them (either kind of quote, a backslash takes the next character with it), so brackets in
// a name do not count and the two cannot disagree about where a string ends before the reader has
// given up on the text anyway. A minus sign must start a number (JUCE's reader takes what follows
// it, after any spaces, for digits, and a failed check of its own says so when it is not).
//
// A number may have 18 digits before any point or exponent, and 9 in its exponent. JUCE's reader
// adds the first up in 64 bits and the second in 32, neither with a check: with more digits the
// sum overflows, which is undefined in C++ and in practice another number, even of the other sign
// (a route's amount of 30 digits read as -1). Nothing Cnoidal writes has such a number. The
// digits after a point are read another way, and may be as many as they like.
enum class JsonShape { fine, tooDeep, tooMany, tooManyNames, notJson };

constexpr int kMaxJsonWholeDigits = 18, kMaxJsonExponentDigits = 9;

inline JsonShape jsonShape (const juce::String& text, const JsonLimits& limits = {})
{
    int depth = 0, values = 0, members = 0;
    std::vector<int> membersAt ((size_t) juce::jmax (0, limits.depth) + 1, 0);      // of the object open at each depth
    for (auto p = text.getCharPointer();;)
    {
        const juce::juce_wchar c = p.getAndAdvance();
        if (c == 0)
            return JsonShape::fine;

        if (c == '"' || c == '\'')
        {
            for (;;)
            {
                const juce::juce_wchar inside = p.getAndAdvance();
                if (inside == 0) return JsonShape::fine;
                if (inside == c) break;
                if (inside == '\\' && p.getAndAdvance() == 0) return JsonShape::fine;
            }
        }
        else if (c == '[' || c == '{')
        {
            if (++depth > limits.depth)
                return JsonShape::tooDeep;
            if (++values > limits.values)
                return JsonShape::tooMany;
            membersAt[(size_t) depth] = 0;
        }
        else if (c == ',')
        {
            if (++values > limits.values)
                return JsonShape::tooMany;
        }
        else if (c == ':')
        {
            if (++membersAt[(size_t) depth] > limits.objectMembers || ++members > limits.members)
                return JsonShape::tooManyNames;
        }
        else if (c == '-')
        {
            auto next = p;
            while (juce::CharacterFunctions::isWhitespace (*next))
                ++next;
            if (! juce::CharacterFunctions::isDigit (*next))
                return JsonShape::notJson;
        }
        else if (juce::CharacterFunctions::isDigit (c))
        {
            // a number, to its end: the digits before a point, those after it, the exponent
            for (int whole = 1; juce::CharacterFunctions::isDigit (*p); ++p)
                if (++whole > kMaxJsonWholeDigits)
                    return JsonShape::notJson;
            if (*p == '.')
                for (++p; juce::CharacterFunctions::isDigit (*p);)
                    ++p;
            if (*p == 'e' || *p == 'E')
            {
                ++p;
                if (*p == '+' || *p == '-')
                    ++p;
                for (int exponent = 0; juce::CharacterFunctions::isDigit (*p); ++p)
                    if (++exponent > kMaxJsonExponentDigits)
                        return JsonShape::notJson;
            }
        }
        else if ((c == ']' || c == '}') && depth > 0)
            --depth;
    }
}

inline juce::Result parseJson (const juce::String& text, juce::var& result, size_t maxBytes, const JsonLimits& limits = {})
{
    result = juce::var();
    if (text.getNumBytesAsUTF8() > maxBytes)
        return juce::Result::fail ("The text is too long.");
    switch (jsonShape (text, limits))
    {
        case JsonShape::tooDeep:      return juce::Result::fail ("The text is nested too deeply.");
        case JsonShape::tooMany:      return juce::Result::fail ("The text holds too many values.");
        case JsonShape::tooManyNames: return juce::Result::fail ("The text holds too many names.");
        case JsonShape::notJson:      return juce::Result::fail ("The text is not JSON.");
        case JsonShape::fine:         break;
    }
    return juce::JSON::parse (text, result);
}

// The text of a file of at most `maxBytes`, read as File::loadFileAsString reads it. Only a plain
// file is read (see isPlainFile), and its size is not taken on trust: no more than `maxBytes` and
// one byte more is ever read, whatever the file holds by the time it is read.
inline juce::Result readTextFile (const juce::File& file, juce::String& text, size_t maxBytes)
{
    text = {};
    if (! isPlainFile (file))
        return juce::Result::fail (file.exists() ? "The file is not a plain file." : "The file is not there.");
    if (file.getSize() > (juce::int64) maxBytes)
        return juce::Result::fail ("The file is too large.");
    juce::FileInputStream in (file);
    if (! in.openedOk())
        return juce::Result::fail ("The file could not be opened.");
    juce::MemoryBlock data;
    if (in.readIntoMemoryBlock (data, (juce::pointer_sized_int) maxBytes + 1) > maxBytes)
        return juce::Result::fail ("The file is too large.");
    text = juce::String::createStringFromData (data.getData(), (int) data.getSize());
    return juce::Result::ok();
}

// A file is measured before it is read at all.
inline juce::Result parseJsonFile (const juce::File& file, juce::var& result, size_t maxBytes, const JsonLimits& limits = {})
{
    result = juce::var();
    juce::String text;
    if (const juce::Result read = readTextFile (file, text, maxBytes); read.failed())
        return read;
    return parseJson (text, result, maxBytes, limits);
}

// A surrogate is one of the two halves UTF-16 writes a character beyond U+FFFF as (an emoji, say).
// On its own it is no character, and its three bytes are not UTF-8. But Windows hands a typed
// emoji to a text box as its two halves, a character each, a juce::String holds them so, and so
// they were written into a project's state: which was then refused as bytes that are not text,
// and the project opened on Init. In `bytes`, every pair of halves becomes the character it stands
// for (four bytes), and a half on its own is left out. True if anything was changed.
inline bool joinSurrogates (std::string& bytes)
{
    const auto byte = [&bytes] (size_t i) { return (unsigned int) (unsigned char) bytes[i]; };
    const auto half = [&] (size_t i, unsigned int from, unsigned int to)        // the three bytes of one, its second byte in that range
    {
        return i + 2 < bytes.size() && byte (i) == 0xed && byte (i + 1) >= from && byte (i + 1) <= to && (byte (i + 2) & 0xc0) == 0x80;
    };
    std::string out;
    bool changed = false;
    for (size_t i = 0; i < bytes.size();)
    {
        if (half (i, 0xa0, 0xaf) && half (i + 3, 0xb0, 0xbf))                   // the first half, then the second
        {
            const unsigned int first = ((byte (i + 1) & 0x0f) << 6) | (byte (i + 2) & 0x3f),
                               second = ((byte (i + 4) & 0x0f) << 6) | (byte (i + 5) & 0x3f);
            const unsigned int c = 0x10000u + (first << 10) + second;
            out += (char) (0xf0 | (c >> 18));
            out += (char) (0x80 | ((c >> 12) & 0x3f));
            out += (char) (0x80 | ((c >> 6) & 0x3f));
            out += (char) (0x80 | (c & 0x3f));
            i += 6;
            changed = true;
        }
        else if (half (i, 0xa0, 0xbf))                                          // one on its own
        {
            i += 3;
            changed = true;
        }
        else
            out += bytes[i++];
    }
    if (changed)
        bytes = std::move (out);
    return changed;
}

// Text as it was typed or handed over, with the same done to it.
inline juce::String withSurrogatesJoined (const juce::String& text)
{
    std::string bytes = text.toStdString();
    return joinSurrogates (bytes) ? juce::String::fromUTF8 (bytes.data(), (int) bytes.size()) : text;
}

// Bytes as text, if they are UTF-8, or are once their surrogates have been joined. Any others are
// not text Cnoidal wrote: false, and not turned into some text.
inline bool textFromUtf8 (const char* bytes, size_t size, juce::String& text)
{
    if (juce::CharPointer_UTF8::isValidString (bytes, (int) size))
    {
        text = juce::String::fromUTF8 (bytes, (int) size);
        return true;
    }
    std::string joined (bytes, size);
    if (! joinSurrogates (joined) || ! juce::CharPointer_UTF8::isValidString (joined.data(), (int) joined.size()))
        return false;
    text = juce::String::fromUTF8 (joined.data(), (int) joined.size());
    return true;
}

// Text from a stream that says nothing true about its length (packed data, a reply from a
// server): read until it ends, or false as soon as there turns out to be more than `maxBytes`,
// or if it is not UTF-8.
inline bool readTextUpTo (juce::InputStream& in, juce::String& text, size_t maxBytes)
{
    juce::MemoryOutputStream out;
    juce::HeapBlock<char> piece (65536);
    for (;;)
    {
        const int got = in.read (piece.getData(), 65536);
        if (got <= 0)
            break;
        if (out.getDataSize() + (size_t) got > maxBytes)
            return false;
        out.write (piece.getData(), (size_t) got);
    }
    // (bytes that are not UTF-8 are not text Cnoidal wrote: refused, not turned into some text)
    return textFromUtf8 (static_cast<const char*> (out.getData()), out.getDataSize(), text);
}

} // namespace cnoidal
