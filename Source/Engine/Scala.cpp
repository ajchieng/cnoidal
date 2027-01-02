// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Scala.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace cno
{

namespace
{
    // The lines of a file, without the comments ("!" in the first column) and without line ends.
    std::vector<std::string> linesOf (const std::string& text)
    {
        std::vector<std::string> lines;
        size_t start = 0;
        while (start <= text.size())
        {
            size_t end = text.find ('\n', start);
            if (end == std::string::npos) end = text.size();
            std::string line = text.substr (start, end - start);
            if (! line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] != '!')
                lines.push_back (std::move (line));
            start = end + 1;
        }
        // a file's last line end does not make one more line
        while (! lines.empty() && lines.back().find_first_not_of (" \t") == std::string::npos)
            lines.pop_back();
        return lines;
    }

    // The first word of a line: what a value is, before anything written after it.
    std::string firstWord (const std::string& line)
    {
        const size_t from = line.find_first_not_of (" \t");
        if (from == std::string::npos) return {};
        const size_t to = line.find_first_of (" \t", from);
        return line.substr (from, to == std::string::npos ? std::string::npos : to - from);
    }

    bool blank (const std::string& line)    { return firstWord (line).empty(); }

    bool readInt (const std::string& word, long long& out)
    {
        if (word.empty()) return false;
        char* end = nullptr;
        out = std::strtoll (word.c_str(), &end, 10);
        return end != nullptr && *end == '\0';
    }

    // (with a point whatever the locale: strtod stopped at the point where a host had made the
    // decimal mark a comma, and "386.3" read as 386 cents, or failed)
    bool readDouble (const std::string& word, double& out)
    {
        if (word.empty()) return false;
        const char* end = readDecimal (word.c_str(), out);
        return end == word.c_str() + word.size() && std::isfinite (out);
    }

    // A step of a scale: cents when it has a point ("386.3"), otherwise a ratio ("5/4", or "2").
    bool readStep (const std::string& word, double& cents)
    {
        if (word.find ('.') != std::string::npos)
            return readDouble (word, cents);

        const size_t slash = word.find ('/');
        long long num = 0, den = 1;
        if (! readInt (word.substr (0, slash), num)) return false;
        if (slash != std::string::npos && ! readInt (word.substr (slash + 1), den)) return false;
        if (num <= 0 || den <= 0) return false;
        cents = 1200.0 * std::log2 ((double) num / (double) den);
        return std::isfinite (cents);
    }

    long long floorDiv (long long a, long long b)   { return a / b - ((a % b != 0) && ((a < 0) != (b < 0)) ? 1 : 0); }

    constexpr int kMaxSteps = 1024;
}

bool parseScale (const std::string& text, Scale& out, std::string& error)
{
    const auto lines = linesOf (text);
    if (lines.size() < 2)
    {
        error = "This is not a Scala scale: it has no number of notes.";
        return false;
    }

    Scale scale;
    if (const size_t from = lines[0].find_first_not_of (" \t"); from != std::string::npos)
        scale.description = lines[0].substr (from, lines[0].find_last_not_of (" \t") + 1 - from);

    long long count = 0;
    if (! readInt (firstWord (lines[1]), count) || count < 1 || count > kMaxSteps)
    {
        error = "This is not a Scala scale: its number of notes (" + firstWord (lines[1]) + ") is not one from 1 to "
              + std::to_string (kMaxSteps) + ".";
        return false;
    }

    for (size_t i = 2; i < lines.size() && (long long) scale.cents.size() < count; ++i)
    {
        if (blank (lines[i])) continue;
        double cents = 0.0;
        if (! readStep (firstWord (lines[i]), cents))
        {
            error = "The scale's note " + std::to_string (scale.cents.size() + 1) + " (" + firstWord (lines[i])
                  + ") is neither cents nor a ratio.";
            return false;
        }
        scale.cents.push_back (cents);
    }
    if ((long long) scale.cents.size() != count)
    {
        error = "The scale says it has " + std::to_string (count) + " notes, and lists " + std::to_string (scale.cents.size()) + ".";
        return false;
    }

    out = std::move (scale);
    return true;
}

bool parseKeyMap (const std::string& text, KeyMap& out, std::string& error)
{
    std::vector<std::string> words;
    for (const auto& line : linesOf (text))
        if (! blank (line))
            words.push_back (firstWord (line));

    static const char* const what[] = { "size", "first key", "last key", "middle key", "reference key", "reference frequency", "octave degree" };
    if (words.size() < 7)
    {
        error = "This is not a Scala keyboard mapping: it has no " + std::string (what[words.size()]) + ".";
        return false;
    }

    KeyMap map;
    long long n[7] {};
    for (int i = 0; i < 7; ++i)
    {
        if (i == 5) continue;
        if (! readInt (words[(size_t) i], n[i]) || n[i] < 0 || n[i] > (i == 0 || i == 6 ? kMaxSteps : 127))
        {
            error = "The keyboard mapping's " + std::string (what[i]) + " (" + words[(size_t) i] + ") is not a number it can be.";
            return false;
        }
    }
    double frequency = 0.0;
    if (! readDouble (words[5], frequency) || frequency <= 0.0 || frequency > 100000.0)
    {
        error = "The keyboard mapping's reference frequency (" + words[5] + ") is not a frequency.";
        return false;
    }

    map.size = (int) n[0];
    map.first = (int) n[1];
    map.last = (int) n[2];
    map.middle = (int) n[3];
    map.reference = (int) n[4];
    map.frequency = frequency;
    map.octaveDegree = (int) n[6];
    // a mapping that lists fewer keys than its size leaves the rest silent
    for (int k = 0; k < map.size; ++k)
    {
        const size_t at = 7 + (size_t) k;
        if (at >= words.size() || words[at] == "x" || words[at] == "X")
        {
            map.degree.push_back (-1);
            continue;
        }
        long long d = 0;
        if (! readInt (words[at], d) || d < 0 || d > 100000)
        {
            error = "The keyboard mapping's key " + std::to_string (k + 1) + " (" + words[at] + ") is neither a scale degree nor x.";
            return false;
        }
        map.degree.push_back ((int) d);
    }

    out = std::move (map);
    return true;
}

bool makeTuning (const Scale& scale, const KeyMap& map, Tuning& out, std::string& error)
{
    if (scale.cents.empty())
    {
        error = "The scale has no notes.";
        return false;
    }
    const long long steps = (long long) scale.cents.size();
    const double period = scale.cents.back();

    // cents above the scale's first note, for a degree counted from it (below it too)
    const auto degreeCents = [&] (long long d)
    {
        const long long q = floorDiv (d, steps), r = d - q * steps;
        return (double) q * period + (r == 0 ? 0.0 : scale.cents[(size_t) (r - 1)]);
    };

    // cents above the middle key, and whether the key plays at all
    const auto keyCents = [&] (int key, bool& plays)
    {
        plays = true;
        const long long rel = key - map.middle;
        if (map.size <= 0)
            return degreeCents (rel);
        const long long rounds = floorDiv (rel, map.size), at = rel - rounds * map.size;
        const int degree = map.degree[(size_t) at];
        if (degree < 0)
        {
            plays = false;
            return 0.0;
        }
        const double octave = degreeCents (map.octaveDegree > 0 ? map.octaveDegree : steps);
        return (double) rounds * octave + degreeCents (degree);
    };

    bool plays = true;
    const double referenceCents = keyCents (map.reference, plays);
    if (! plays)
    {
        error = "The keyboard mapping's reference key plays no note.";
        return false;
    }
    const double referencePitch = 69.0 + 12.0 * std::log2 (map.frequency / 440.0);

    // Refused: a scale that gives a key no pitch at all (a period of 1e308 cents), or puts a key
    // near the reference key beyond what the voices can play (a step of 1/99999999999999999999,
    // a reference of 0.0001 Hz). It could not be played as the file says. Near is within one
    // round of the scale or the mapping, and at most an octave of keys, either side. Further out,
    // a scale of few notes played a note a key (five to the octave, say) runs past hearing at both
    // ends of the keyboard: those keys are held at the edge of what can be played, as inaudible
    // there as where the scale puts them.
    const long long cycle = map.size > 0 ? (long long) map.size : steps;
    const int nearby = (int) std::min (12LL, cycle);
    const auto midiNote = [] (double pitch)
    {
        char text[32];
        std::snprintf (text, sizeof (text), "%.5g", pitch);
        return std::string (text);
    };

    Tuning t;
    int sounding = 0;
    for (int key = 0; key < 128; ++key)
    {
        const double cents = keyCents (key, plays);
        t.silent[key] = ! plays || key < map.first || key > map.last;
        if (t.silent[key])
        {
            t.pitch[key] = (float) key;
            continue;
        }
        const double pitch = referencePitch + (cents - referenceCents) / 100.0;
        if (! std::isfinite (pitch))
        {
            error = "The scale's notes are too far apart: MIDI key " + std::to_string (key) + " gets no pitch at all.";
            return false;
        }
        if (std::abs (key - map.reference) <= nearby && (pitch < (double) Tuning::lowest || pitch > (double) Tuning::highest))
        {
            error = "The tuning puts MIDI key " + std::to_string (key) + " at note " + midiNote (pitch) + ", and only notes "
                  + midiNote (Tuning::lowest) + " to " + midiNote (Tuning::highest) + " can be played.";
            return false;
        }
        t.pitch[key] = (float) std::clamp (pitch, (double) Tuning::lowest, (double) Tuning::highest);
        ++sounding;
    }
    if (sounding == 0)
    {
        error = "The keyboard mapping leaves every key silent.";
        return false;
    }
    t.keysPerRound = (int) std::clamp (cycle, 1LL, 127LL);       // (a round longer than the keyboard: as far as it goes)
    out = t;
    return true;
}

const std::vector<BuiltInScale>& builtInScales()
{
    static const std::vector<BuiltInScale> list = []
    {
        const auto ratios = [] (const char* description, std::initializer_list<const char*> steps)
        {
            std::string s = "! Cnoidal\n" + std::string (description) + "\n " + std::to_string (steps.size()) + "\n!\n";
            for (const char* r : steps) s += " " + std::string (r) + "\n";
            return s;
        };
        // (Each step is given a point whatever the locale: printf writes the decimal mark of the
        // locale the host has set, and a step is read as cents only when it has a point. Under a
        // locale with a comma these four scales were refused when picked from the tuning menu,
        // "note 1 (63,15789) is neither cents nor a ratio". The mark printf is using is found by
        // writing a half, as for the parameters' text.)
        const auto equal = [] (const char* description, int count, double periodCents)
        {
            std::string s = "! Cnoidal\n" + std::string (description) + "\n " + std::to_string (count) + "\n!\n";
            char buf[48], half[16];
            std::snprintf (half, sizeof (half), "%.1f", 0.5);
            const size_t halfLength = std::strlen (half);
            const std::string mark = halfLength > 2 ? std::string (half + 1, halfLength - 2) : std::string (".");
            for (int i = 1; i <= count; ++i)
            {
                std::snprintf (buf, sizeof (buf), " %.5f\n", periodCents * i / count);
                std::string step (buf);
                if (const size_t at = step.find (mark); mark != "." && at != std::string::npos)
                    step.replace (at, mark.size(), ".");
                s += step;
            }
            return s;
        };
        return std::vector<BuiltInScale> {
            { "Just intonation (5-limit)", ratios ("5-limit just intonation, on C",
                    { "16/15", "9/8", "6/5", "5/4", "4/3", "45/32", "3/2", "8/5", "5/3", "9/5", "15/8", "2/1" }) },
            { "Pythagorean", ratios ("Pythagorean tuning, on C",
                    { "256/243", "9/8", "32/27", "81/64", "4/3", "729/512", "3/2", "128/81", "27/16", "16/9", "243/128", "2/1" }) },
            { "Quarter-comma meantone", ratios ("Quarter-comma meantone, on C",
                    { "76.04900", "193.15686", "310.26471", "386.31371", "503.42157", "579.47057",
                      "696.57843", "772.62743", "889.73529", "1006.84314", "1082.89214", "2/1" }) },
            { "19 equal steps", equal ("19 equal steps to the octave", 19, 1200.0) },
            { "24 equal steps (quarter tones)", equal ("24 equal steps to the octave", 24, 1200.0) },
            { "31 equal steps", equal ("31 equal steps to the octave", 31, 1200.0) },
            { "Bohlen-Pierce (13 steps of 3/1)", equal ("Bohlen-Pierce: 13 equal steps to the tritave (3/1)", 13, 1200.0 * std::log2 (3.0)) },
        };
    }();
    return list;
}

} // namespace cno
