// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "Params.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <unordered_map>

namespace cno
{

// ---------------------------------------------------------------------------------------------
// A position or a value that is not a number stands for nothing: the default takes its place.
// Every modulated value passes through toValue(), so this also covers a route gone wrong.
float ParamInfo::toValue (float n) const noexcept
{
    if (! std::isfinite (n))
        return def;
    n = clamp01 (n);
    if (isDiscrete())
        return min + std::round (n * (max - min));

    switch (map)
    {
        case PMap::Linear: return min + (max - min) * n;
        case PMap::Pow2:   return min + (max - min) * n * n;
        case PMap::Pow3:   return min + (max - min) * n * n * n;
        case PMap::Pow4:   { const float n2 = n * n; return min + (max - min) * n2 * n2; }
        case PMap::Exp:    return min * std::exp (n * logRange);
        case PMap::BiPow3: { const float t = 2.0f * n - 1.0f; return max * t * t * t; }
    }
    return min;
}

float ParamInfo::toNorm (float value) const noexcept
{
    if (max <= min)
        return 0.0f;
    if (! std::isfinite (value))
        value = def;
    value = clamp (value, min, max);
    const float lin = (value - min) / (max - min);
    if (isDiscrete())
        return lin;

    switch (map)
    {
        case PMap::Linear: return lin;
        case PMap::Pow2:   return std::sqrt (lin);
        case PMap::Pow3:   return std::cbrt (lin);
        case PMap::Pow4:   return std::sqrt (std::sqrt (lin));
        case PMap::Exp:    return std::log (value / min) / logRange;
        case PMap::BiPow3: return 0.5f + 0.5f * std::cbrt (value / max);
    }
    return lin;
}

// ---------------------------------------------------------------------------------------------
// The C library writes and reads numbers with the decimal mark of the locale the process has set,
// and a host may set one where it is a comma (GTK and Qt programs on Linux do): a cutoff was shown
// as "2,50 kHz", which then read back as 20 Hz, and Return on a value box left as it was said "is
// not a value". So a number is written as printf writes it and then given a point (the mark printf
// is using is found by writing a half), and read by readDecimal below, which knows only the point.
static std::string fmt (const char* f, double v)
{
    char buf[64], half[16];
    std::snprintf (buf, sizeof (buf), f, v);
    std::snprintf (half, sizeof (half), "%.1f", 0.5);
    std::string s (buf);
    const size_t length = std::strlen (half);
    if (length > 2)
    {
        const std::string mark (half + 1, length - 2);              // between the 0 and the 5
        if (const size_t at = s.find (mark); mark != "." && at != std::string::npos)
            s.replace (at, mark.size(), ".");
    }
    return s;
}

// (see Params.h)
const char* readDecimal (const char* s, double& out) noexcept
{
    const auto isDigit = [] (char c) { return c >= '0' && c <= '9'; };
    const char* p = s;
    const bool negative = *p == '-';
    if (*p == '+' || *p == '-')
        ++p;

    // up to 18 significant digits, exactly; any more only move the point
    unsigned long long digits = 0;
    int significant = 0, exponent = 0, seen = 0;
    for (; isDigit (*p); ++p, ++seen)
    {
        if (significant < 18)
        {
            digits = digits * 10 + (unsigned long long) (*p - '0');
            significant += digits != 0 ? 1 : 0;
        }
        else
            ++exponent;
    }
    if (*p == '.')
        for (++p; isDigit (*p); ++p, ++seen)
            if (significant < 18)
            {
                digits = digits * 10 + (unsigned long long) (*p - '0');
                significant += digits != 0 ? 1 : 0;
                --exponent;
            }
    if (seen == 0)
        return s;

    if (*p == 'e' || *p == 'E')
    {
        const char* q = p + 1;
        const bool down = *q == '-';
        if (*q == '+' || *q == '-')
            ++q;
        if (isDigit (*q))
        {
            int e = 0;
            for (; isDigit (*q); ++q)
                e = std::min (e * 10 + (*q - '0'), 100000);
            exponent += down ? -e : e;
            p = q;
        }
    }

    // (strtod's own answer for up to 15 digits and powers of ten up to 22, which is everything
    // anyone types: both are exact, and multiplying or dividing rounds once. A power past a
    // double's range gives infinity or zero, as strtod does.)
    double v = (double) digits;
    if (exponent > 0)      v *= std::pow (10.0, (double) exponent);
    else if (exponent < 0) v /= std::pow (10.0, (double) -exponent);
    out = negative ? -v : v;
    return p;
}

static std::string noteName (int midi)
{
    static const char* const names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    midi = clampi (midi, 0, 127);
    return std::string (names[midi % 12]) + std::to_string (midi / 12 - 2);     // 60 = C3
}

static std::string formatTimeSeconds (double s)
{
    if (s < 0.00995)  return fmt ("%.2f ms", s * 1000.0);
    if (s < 0.0995)   return fmt ("%.1f ms", s * 1000.0);
    if (s < 0.9995)   return fmt ("%.0f ms", s * 1000.0);
    return fmt ("%.2f s", s);
}

std::string ParamInfo::format (float value) const
{
    if (type == PType::Bool)
        return value >= 0.5f ? "On" : "Off";

    if (type == PType::Choice)
    {
        const int i = clampi ((int) std::lround (value - min), 0, (int) choices.size() - 1);
        return choices.empty() ? std::string() : choices[(size_t) i];
    }

    const double v = value;
    switch (unit)
    {
        case PUnit::None:      return type == PType::Int ? fmt ("%.0f", v) : fmt ("%.2f", v);
        case PUnit::Percent:   return fmt (std::abs (v) < 0.0995 && v != 0.0 ? "%.1f%%" : "%.0f%%", v * 100.0);
        case PUnit::BiPercent: return fmt (v > 0.0005 ? "+%.0f%%" : "%.0f%%", v * 100.0);
        case PUnit::Db:
            if (id == "master_volume" && v <= min + 0.01) return "-inf dB";
            return fmt (v > 0.05 ? "+%.1f dB" : "%.1f dB", std::abs (v) < 0.05 ? 0.0 : v);
        case PUnit::Hz:
            if (v < 9.995)   return fmt ("%.2f Hz", v);
            if (v < 99.95)   return fmt ("%.1f Hz", v);
            if (v < 999.5)   return fmt ("%.0f Hz", v);
            if (v < 9995.0)  return fmt ("%.2f kHz", v / 1000.0);
            return fmt ("%.1f kHz", v / 1000.0);
        case PUnit::Seconds:   return formatTimeSeconds (v);
        case PUnit::Ms:        return formatTimeSeconds (v * 0.001);
        case PUnit::Semis:
            if (type == PType::Int) return fmt (v > 0.5 ? "+%.0f st" : "%.0f st", v);
            return fmt (v > 0.005 ? "+%.2f st" : "%.2f st", std::abs (v) < 0.005 ? 0.0 : v);
        case PUnit::Cents:     return fmt (v > 0.05 ? "+%.1f ct" : "%.1f ct", std::abs (v) < 0.05 ? 0.0 : v);
        case PUnit::Octaves:   return fmt (v > 0.5 ? "+%.0f oct" : "%.0f oct", v);
        case PUnit::Pan:
            if (std::abs (v) < 0.005) return "C";
            return fmt (v < 0.0 ? "%.0f L" : "%.0f R", std::abs (v) * 100.0);
        case PUnit::Ratio:     return fmt ("%.1f:1", v);
        case PUnit::Degrees:   return fmt ("%.0f\xC2\xB0", v * 360.0);
        case PUnit::Voices:    return fmt ("%.0f", v);
        case PUnit::Note:      return noteName ((int) std::lround (v));
        case PUnit::PerSecond: return fmt (v < 9.95 ? "%.1f /s" : "%.0f /s", v);
        case PUnit::Times:     return fmt ("%.2fx", v);
    }
    return fmt ("%.2f", v);
}

// (By hand, and for ASCII only. The C library's isspace and tolower go by the locale the host has
// set, one byte at a time: under a UTF-8 locale on macOS they take the second byte of the degree
// sign for a space and change its first, so a PHASE typed back as it is shown (90 and the sign)
// was refused. As under the C locale, a byte outside ASCII is neither a space nor a capital.)
static std::string lowerTrim (const std::string& s)
{
    const auto isSpace = [] (char c) { return c == ' ' || (c >= '\t' && c <= '\r'); };
    size_t a = 0, b = s.size();
    while (a < b && isSpace (s[a])) ++a;
    while (b > a && isSpace (s[b - 1])) --b;
    std::string r = s.substr (a, b - a);
    for (auto& c : r)
        if (c >= 'A' && c <= 'Z') c = (char) (c - 'A' + 'a');
    return r;
}

namespace
{
    // What may follow the number when it is typed, by unit (already in lower case and trimmed)
    bool knownSuffix (PUnit unit, const std::string& s)
    {
        if (s.empty())
            return true;
        const auto oneOf = [&s] (std::initializer_list<const char*> names)
        {
            for (const char* n : names)
                if (s == n) return true;
            return false;
        };
        switch (unit)
        {
            case PUnit::Percent:
            case PUnit::BiPercent: return oneOf ({ "%" });
            case PUnit::Db:        return oneOf ({ "db" });
            case PUnit::Hz:        return oneOf ({ "hz", "k", "khz" });
            case PUnit::Seconds:
            case PUnit::Ms:        return oneOf ({ "s", "sec", "secs", "second", "seconds", "ms", "msec", "millisecond", "milliseconds" });
            case PUnit::Semis:     return oneOf ({ "st", "semi", "semis", "semitone", "semitones" });
            case PUnit::Cents:     return oneOf ({ "ct", "c", "cent", "cents" });
            case PUnit::Octaves:   return oneOf ({ "oct", "octave", "octaves" });
            case PUnit::Pan:       return oneOf ({ "%", "l", "r", "left", "right", "% l", "% r", "%l", "%r" });
            case PUnit::Ratio:     return oneOf ({ ":1" });
            case PUnit::Degrees:   return oneOf ({ "\xc2\xb0", "deg", "degree", "degrees" });
            case PUnit::Voices:    return oneOf ({ "voice", "voices" });
            case PUnit::PerSecond: return oneOf ({ "/s", "hz", "per second" });
            case PUnit::Times:     return oneOf ({ "x" });
            case PUnit::None:
            case PUnit::Note:      return false;
        }
        return false;
    }
}

bool ParamInfo::parse (const std::string& text, float& out, bool typed) const
{
    std::string t = lowerTrim (text);
    if (t.empty())
        return false;
    // "2,5" is two and a half where a comma is the decimal point: one comma and no point is taken
    // to be one (it used to end the number, and "2,5k" set a cutoff of 2 Hz)
    if (std::count (t.begin(), t.end(), ',') == 1 && t.find ('.') == std::string::npos)
        t[t.find (',')] = '.';

    if (type == PType::Bool)
    {
        if (t == "on" || t == "1" || t == "true" || t == "yes")  { out = 1.0f; return true; }
        if (t == "off" || t == "0" || t == "false" || t == "no") { out = 0.0f; return true; }
        return false;
    }

    if (type == PType::Choice)
    {
        for (size_t i = 0; i < choices.size(); ++i)
            if (lowerTrim (choices[i]) == t) { out = min + (float) i; return true; }
        char* end = nullptr;
        const long idx = std::strtol (t.c_str(), &end, 10);
        if (end != t.c_str() && idx >= 1 && idx <= (long) choices.size()) { out = min + (float) (idx - 1); return true; }
        return false;
    }

    if (unit == PUnit::Note)
    {
        static const char* const names[12] = { "c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b" };
        for (int n = 11; n >= 0; --n)
        {
            const std::string nm = names[n];
            if (t.compare (0, nm.size(), nm) == 0 && t.size() > nm.size())
            {
                char* end = nullptr;
                const long oct = std::strtol (t.c_str() + nm.size(), &end, 10);
                if (end != t.c_str() + nm.size()) { out = clamp ((float) ((oct + 2) * 12 + n), min, max); return true; }
            }
        }
    }

    if (unit == PUnit::Db && (t.rfind ("-inf", 0) == 0)) { out = min; return true; }

    if (unit == PUnit::Pan)
    {
        if (t == "c" || t == "center" || t == "centre") { out = 0.0f; return true; }
    }

    double v = 0.0;
    const char* end = readDecimal (t.c_str(), v);
    if (end == t.c_str())
        return false;
    std::string suffix = lowerTrim (std::string (end));
    if (typed && ! knownSuffix (unit, suffix))
        return false;

    switch (unit)
    {
        case PUnit::Percent:
        case PUnit::BiPercent: v *= 0.01; break;
        case PUnit::Degrees:   v /= 360.0; break;
        case PUnit::Hz:        if (! suffix.empty() && suffix[0] == 'k') v *= 1000.0; break;
        case PUnit::Seconds:
            if (suffix.rfind ("ms", 0) == 0) v *= 0.001;
            else if (suffix.empty() && v > max) v *= 0.001;          // bare number larger than the range: assume ms
            break;
        case PUnit::Ms:
            if (suffix == "s" || suffix.rfind ("sec", 0) == 0) v *= 1000.0;
            break;
        case PUnit::Pan:
            v *= 0.01;
            if (! suffix.empty() && suffix[0] == 'l') v = -std::abs (v);
            break;
        default: break;
    }

    if (! std::isfinite (v))
        return false;                                               // "nan", "inf", "1e999": text, not a value
    out = clamp ((float) v, min, max);
    if (isDiscrete())
        out = std::round (out);
    return true;
}

// ---------------------------------------------------------------------------------------------
namespace
{
struct Builder
{
    std::vector<ParamInfo> t;
    Builder() { t.resize ((size_t) kNumParams); }

    ParamInfo& add (int id, std::string sid, std::string name, std::string label, std::string group)
    {
        auto& p = t[(size_t) id];
        p.id = std::move (sid); p.name = std::move (name); p.label = std::move (label); p.group = std::move (group);
        return p;
    }

    void F (int id, std::string sid, std::string name, std::string label, std::string group,
            float mn, float mx, float def, PMap map, PUnit unit, uint32_t flags)
    {
        auto& p = add (id, std::move (sid), std::move (name), std::move (label), std::move (group));
        p.type = PType::Float; p.min = mn; p.max = mx; p.def = def; p.map = map; p.unit = unit; p.flags = flags;
        if (map == PMap::Exp) p.logRange = std::log (mx / mn);
    }

    void I (int id, std::string sid, std::string name, std::string label, std::string group,
            int mn, int mx, int def, PUnit unit, uint32_t flags)
    {
        auto& p = add (id, std::move (sid), std::move (name), std::move (label), std::move (group));
        p.type = PType::Int; p.min = (float) mn; p.max = (float) mx; p.def = (float) def; p.unit = unit; p.flags = flags;
    }

    void C (int id, std::string sid, std::string name, std::string label, std::string group,
            std::vector<std::string> choices, int def, uint32_t flags)
    {
        auto& p = add (id, std::move (sid), std::move (name), std::move (label), std::move (group));
        p.type = PType::Choice; p.min = 0.0f; p.max = (float) (choices.size() - 1); p.def = (float) def;
        p.choices = std::move (choices); p.flags = flags;
    }

    void B (int id, std::string sid, std::string name, std::string label, std::string group, bool def, uint32_t flags)
    {
        auto& p = add (id, std::move (sid), std::move (name), std::move (label), std::move (group));
        p.type = PType::Bool; p.min = 0.0f; p.max = 1.0f; p.def = def ? 1.0f : 0.0f; p.flags = flags;
    }
};

std::vector<std::string> divisionChoices()
{
    std::vector<std::string> v;
    for (int i = 0; i < kNumDivisions; ++i) v.emplace_back (divisionNames()[i]);
    return v;
}

std::vector<std::string> filterTypeChoices()
{
    return { "LP 12", "LP 24", "HP 12", "HP 24", "BP 12", "BP 24", "Notch", "Peak", "Morph 12", "Morph 24",
             "Ladder LP12", "Ladder LP24", "Ladder BP12", "Ladder HP24",
             "Comb +", "Comb -", "Formant", "Phaser" };
}

std::vector<ParamInfo> buildTable()
{
    Builder b;
    const auto L = PMap::Linear;
    const uint32_t A   = kAuto;
    const uint32_t AV  = kAuto | kModVoice | kSmooth;      // automatable, per-voice modulation target
    const uint32_t AG  = kAuto | kModGlobal | kSmooth;     // automatable, global modulation target
    const uint32_t AS  = kAuto | kSmooth;

    // ---- master / voice -------------------------------------------------------------------
    b.F (pid::MasterVolume, "master_volume", "Master Volume", "MASTER", "Master", -60.0f, 12.0f, 0.0f, L, PUnit::Db, AG);
    b.F (pid::MasterTune,   "master_tune",   "Master Tune",   "TUNE",   "Master", -100.0f, 100.0f, 0.0f, L, PUnit::Cents, AS);
    b.I (pid::Transpose,    "transpose",     "Transpose",     "TRANSPOSE", "Master", -24, 24, 0, PUnit::Semis, A);
    b.I (pid::PolyVoices,   "poly_voices",   "Polyphony",     "VOICES", "Voice", 1, kMaxVoices, 16, PUnit::Voices, 0);
    b.C (pid::VoiceMode,    "voice_mode",    "Voice Mode",    "MODE",   "Voice", { "Poly", "Mono", "Legato" }, 0, A);
    b.F (pid::GlideTime,    "glide_time",    "Glide Time",    "GLIDE",  "Voice", 0.0f, 5.0f, 0.0f, PMap::Pow3, PUnit::Seconds, A);
    b.B (pid::GlideLegato,  "glide_legato",  "Glide Legato Only", "LEGATO", "Voice", false, A);
    b.I (pid::BendUp,       "bend_up",       "Bend Range Up",   "BEND UP",   "Voice", 0, 48, 2, PUnit::Semis, 0);
    b.I (pid::BendDown,     "bend_down",     "Bend Range Down", "BEND DOWN", "Voice", 0, 48, 2, PUnit::Semis, 0);
    b.F (pid::VelSens,      "vel_sens",      "Velocity Sensitivity", "VELOCITY", "Voice", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, A);
    b.F (pid::AmpLevel,     "amp_level",     "Amp Level",     "LEVEL",  "Voice", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AV);
    b.F (pid::VoicePan,     "voice_pan",     "Voice Pan",     "PAN",    "Voice", -1.0f, 1.0f, 0.0f, L, PUnit::Pan, AV);
    b.B (pid::LimiterOn,    "limiter_on",    "Limiter",       "LIMITER", "Master", true, A);
    b.C (pid::Oversample,   "oversample",    "Oversampling",  "QUALITY", "Master", { "1x", "2x", "4x" }, 1, 0);
    b.B (pid::MpeOn,        "mpe_on",        "MPE",           "MPE",    "Voice", false, 0);
    b.I (pid::MpeBend,      "mpe_bend",      "MPE Bend Range", "MPE BEND", "Voice", 1, 96, 48, PUnit::Semis, 0);
    b.F (pid::FilterRouting, "filter_routing", "Filter Routing", "ROUTING", "Filters", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AV);

    for (int i = 0; i < kNumMacros; ++i)
    {
        const std::string n = std::to_string (i + 1);
        b.F (pid::Macro1 + i, "macro" + n, "Macro " + n, "MACRO " + n, "Macros", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AS);
    }

    // ---- sub oscillator -------------------------------------------------------------------
    b.B (pid::SubOn,        "sub_on",        "Sub On",        "SUB",    "Sub", false, A);
    b.C (pid::SubShape,     "sub_shape",     "Sub Shape",     "SHAPE",  "Sub", { "Sine", "Triangle", "Saw", "Square", "Pulse" }, 0, A);
    b.I (pid::SubOctave,    "sub_octave",    "Sub Octave",    "OCT",    "Sub", -4, 2, -1, PUnit::Octaves, A);
    b.F (pid::SubLevel,     "sub_level",     "Sub Level",     "LEVEL",  "Sub", 0.0f, 1.0f, 0.75f, L, PUnit::Percent, AV);
    b.F (pid::SubPan,       "sub_pan",       "Sub Pan",       "PAN",    "Sub", -1.0f, 1.0f, 0.0f, L, PUnit::Pan, AV);
    b.F (pid::SubFilterBal, "sub_filter_bal", "Sub Filter Balance", "F1 / F2", "Sub", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
    b.B (pid::SubDirect,    "sub_direct",    "Sub Direct Out", "DIRECT", "Sub", false, A);

    // ---- noise ----------------------------------------------------------------------------
    b.B (pid::NoiseOn,      "noise_on",      "Noise On",      "NOISE",  "Noise", false, A);
    b.C (pid::NoiseType,    "noise_type",    "Noise Type",    "TYPE",   "Noise", { "White", "Pink", "Brown", "Blue", "Crackle", "Digital" }, 0, A);
    b.F (pid::NoiseLevel,   "noise_level",   "Noise Level",   "LEVEL",  "Noise", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AV);
    b.F (pid::NoisePan,     "noise_pan",     "Noise Pan",     "PAN",    "Noise", -1.0f, 1.0f, 0.0f, L, PUnit::Pan, AV);
    b.F (pid::NoiseColor,   "noise_color",   "Noise Color",   "COLOR",  "Noise", -1.0f, 1.0f, 0.0f, L, PUnit::BiPercent, AV);
    b.F (pid::NoiseWidth,   "noise_width",   "Noise Width",   "WIDTH",  "Noise", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AV);
    b.F (pid::NoiseFilterBal, "noise_filter_bal", "Noise Filter Balance", "F1 / F2", "Noise", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
    b.B (pid::NoiseDirect,  "noise_direct",  "Noise Direct Out", "DIRECT", "Noise", false, A);

    // ---- arpeggiator ----------------------------------------------------------------------
    b.B (pid::ArpOn,        "arp_on",        "Arp On",        "ARP",    "Arp", false, A);
    b.C (pid::ArpMode,      "arp_mode",      "Arp Mode",      "MODE",   "Arp", { "Up", "Down", "Up / Down", "Down / Up", "Random", "As Played", "Chord" }, 0, A);
    b.I (pid::ArpOctaves,   "arp_octaves",   "Arp Octaves",   "OCTAVES", "Arp", 1, 4, 1, PUnit::None, A);
    b.C (pid::ArpRate,      "arp_rate",      "Arp Rate",      "RATE",   "Arp", divisionChoices(), 14, A);
    b.F (pid::ArpGate,      "arp_gate",      "Arp Gate",      "GATE",   "Arp", 0.05f, 1.0f, 0.5f, L, PUnit::Percent, A);
    b.F (pid::ArpSwing,     "arp_swing",     "Arp Swing",     "SWING",  "Arp", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, A);
    b.B (pid::ArpHold,      "arp_hold",      "Arp Hold",      "HOLD",   "Arp", false, A);

    // ---- distortion -----------------------------------------------------------------------
    b.B (pid::DistOn,       "dist_on",       "Distortion On", "DISTORTION", "Distortion", false, A);
    b.C (pid::DistType,     "dist_type",     "Distortion Type", "TYPE", "Distortion",
         { "Soft Clip", "Hard Clip", "Tube", "Tape", "Wavefold", "Sine Fold", "Rectify", "Bitcrush", "Downsample" }, 0, A);
    b.F (pid::DistDrive,    "dist_drive",    "Distortion Drive", "DRIVE", "Distortion", 0.0f, 1.0f, 0.35f, L, PUnit::Percent, AG);
    b.F (pid::DistTone,     "dist_tone",     "Distortion Tone",  "TONE",  "Distortion", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);
    b.F (pid::DistMix,      "dist_mix",      "Distortion Mix",   "MIX",   "Distortion", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);
    b.F (pid::DistLevel,    "dist_level",    "Distortion Level", "LEVEL", "Distortion", -24.0f, 12.0f, 0.0f, L, PUnit::Db, AG);

    // ---- compressor -----------------------------------------------------------------------
    b.B (pid::CompOn,       "comp_on",       "Compressor On", "COMPRESSOR", "Compressor", false, A);
    b.F (pid::CompThresh,   "comp_thresh",   "Compressor Threshold", "THRESHOLD", "Compressor", -60.0f, 0.0f, -18.0f, L, PUnit::Db, AG);
    b.F (pid::CompRatio,    "comp_ratio",    "Compressor Ratio",   "RATIO",   "Compressor", 1.0f, 20.0f, 4.0f, PMap::Pow2, PUnit::Ratio, AG);
    b.F (pid::CompAttack,   "comp_attack",   "Compressor Attack",  "ATTACK",  "Compressor", 0.1f, 200.0f, 10.0f, PMap::Pow3, PUnit::Ms, AG);
    b.F (pid::CompRelease,  "comp_release",  "Compressor Release", "RELEASE", "Compressor", 5.0f, 2000.0f, 120.0f, PMap::Pow3, PUnit::Ms, AG);
    b.F (pid::CompMakeup,   "comp_makeup",   "Compressor Makeup",  "MAKEUP",  "Compressor", 0.0f, 24.0f, 0.0f, L, PUnit::Db, AG);
    b.F (pid::CompMix,      "comp_mix",      "Compressor Mix",     "MIX",     "Compressor", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);

    // ---- multiband dynamics ---------------------------------------------------------------
    b.B (pid::MbOn,         "mb_on",         "Multiband On",  "MULTIBAND", "Multiband", false, A);
    b.F (pid::MbDepth,      "mb_depth",      "Multiband Depth",    "DEPTH",  "Multiband", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::MbTime,       "mb_time",       "Multiband Time",     "TIME",   "Multiband", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::MbUp,         "mb_up",         "Multiband Upward",   "UPWARD", "Multiband", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);
    b.F (pid::MbDown,       "mb_down",       "Multiband Downward", "DOWNWARD", "Multiband", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);
    b.F (pid::MbLow,        "mb_low",        "Multiband Low Gain",  "LOW",   "Multiband", -12.0f, 12.0f, 0.0f, L, PUnit::Db, AG);
    b.F (pid::MbMid,        "mb_mid",        "Multiband Mid Gain",  "MID",   "Multiband", -12.0f, 12.0f, 0.0f, L, PUnit::Db, AG);
    b.F (pid::MbHigh,       "mb_high",       "Multiband High Gain", "HIGH",  "Multiband", -12.0f, 12.0f, 0.0f, L, PUnit::Db, AG);
    b.F (pid::MbOut,        "mb_out",        "Multiband Output",    "OUTPUT", "Multiband", -24.0f, 12.0f, 0.0f, L, PUnit::Db, AG);

    // ---- chorus ---------------------------------------------------------------------------
    b.B (pid::ChorusOn,     "chorus_on",     "Chorus On",     "CHORUS", "Chorus", false, A);
    b.F (pid::ChorusRate,   "chorus_rate",   "Chorus Rate",   "RATE",   "Chorus", 0.02f, 10.0f, 0.6f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::ChorusDepth,  "chorus_depth",  "Chorus Depth",  "DEPTH",  "Chorus", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::ChorusDelay,  "chorus_delay",  "Chorus Delay",  "DELAY",  "Chorus", 1.0f, 30.0f, 8.0f, L, PUnit::Ms, AG);
    b.F (pid::ChorusFb,     "chorus_fb",     "Chorus Feedback", "FEEDBACK", "Chorus", 0.0f, 0.9f, 0.1f, L, PUnit::Percent, AG);
    b.F (pid::ChorusMix,    "chorus_mix",    "Chorus Mix",    "MIX",    "Chorus", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);

    // ---- flanger --------------------------------------------------------------------------
    b.B (pid::FlangerOn,    "flanger_on",    "Flanger On",    "FLANGER", "Flanger", false, A);
    b.F (pid::FlangerRate,  "flanger_rate",  "Flanger Rate",  "RATE",   "Flanger", 0.01f, 10.0f, 0.25f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::FlangerDepth, "flanger_depth", "Flanger Depth", "DEPTH",  "Flanger", 0.0f, 1.0f, 0.6f, L, PUnit::Percent, AG);
    b.F (pid::FlangerFb,    "flanger_fb",    "Flanger Feedback", "FEEDBACK", "Flanger", -0.95f, 0.95f, 0.5f, L, PUnit::BiPercent, AG);
    b.F (pid::FlangerStereo, "flanger_stereo", "Flanger Stereo", "STEREO", "Flanger", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::FlangerMix,   "flanger_mix",   "Flanger Mix",   "MIX",    "Flanger", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);

    // ---- phaser ---------------------------------------------------------------------------
    b.B (pid::PhaserOn,     "phaser_on",     "Phaser On",     "PHASER", "Phaser", false, A);
    b.F (pid::PhaserRate,   "phaser_rate",   "Phaser Rate",   "RATE",   "Phaser", 0.01f, 10.0f, 0.4f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::PhaserDepth,  "phaser_depth",  "Phaser Depth",  "DEPTH",  "Phaser", 0.0f, 1.0f, 0.6f, L, PUnit::Percent, AG);
    b.F (pid::PhaserFreq,   "phaser_freq",   "Phaser Frequency", "FREQ", "Phaser", 50.0f, 8000.0f, 800.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::PhaserFb,     "phaser_fb",     "Phaser Feedback", "FEEDBACK", "Phaser", -0.95f, 0.95f, 0.4f, L, PUnit::BiPercent, AG);
    b.F (pid::PhaserStereo, "phaser_stereo", "Phaser Stereo", "STEREO", "Phaser", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::PhaserMix,    "phaser_mix",    "Phaser Mix",    "MIX",    "Phaser", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);

    // ---- delay ----------------------------------------------------------------------------
    b.B (pid::DelayOn,      "delay_on",      "Delay On",      "DELAY",  "Delay", false, A);
    b.B (pid::DelaySync,    "delay_sync",    "Delay Sync",    "SYNC",   "Delay", true, A);
    b.F (pid::DelayTime,    "delay_time",    "Delay Time",    "TIME",   "Delay", 1.0f, 2000.0f, 300.0f, PMap::Pow2, PUnit::Ms, AG);
    b.C (pid::DelayDiv,     "delay_div",     "Delay Division", "TIME",  "Delay", divisionChoices(), 10, A);
    b.F (pid::DelayFb,      "delay_fb",      "Delay Feedback", "FEEDBACK", "Delay", 0.0f, 1.0f, 0.4f, L, PUnit::Percent, AG);
    b.C (pid::DelayMode,    "delay_mode",    "Delay Mode",    "MODE",   "Delay", { "Stereo", "Ping Pong", "Wide" }, 1, A);
    b.F (pid::DelayLowCut,  "delay_lowcut",  "Delay Low Cut", "LOW CUT", "Delay", 20.0f, 2000.0f, 120.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::DelayHighCut, "delay_highcut", "Delay High Cut", "HIGH CUT", "Delay", 500.0f, 20000.0f, 8000.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::DelayMix,     "delay_mix",     "Delay Mix",     "MIX",    "Delay", 0.0f, 1.0f, 0.3f, L, PUnit::Percent, AG);

    // ---- reverb ---------------------------------------------------------------------------
    b.B (pid::ReverbOn,     "reverb_on",     "Reverb On",     "REVERB", "Reverb", false, A);
    b.F (pid::ReverbSize,   "reverb_size",   "Reverb Size",   "SIZE",   "Reverb", 0.0f, 1.0f, 0.6f, L, PUnit::Percent, AG);
    b.F (pid::ReverbDecay,  "reverb_decay",  "Reverb Decay",  "DECAY",  "Reverb", 0.2f, 30.0f, 2.5f, PMap::Exp, PUnit::Seconds, AG);
    b.F (pid::ReverbPredelay, "reverb_predelay", "Reverb Pre-delay", "PRE-DELAY", "Reverb", 0.0f, 250.0f, 10.0f, PMap::Pow2, PUnit::Ms, AG);
    b.F (pid::ReverbDamp,   "reverb_damp",   "Reverb Damping", "DAMPING", "Reverb", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::ReverbLowCut, "reverb_lowcut", "Reverb Low Cut", "LOW CUT", "Reverb", 20.0f, 1000.0f, 100.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::ReverbHighCut, "reverb_highcut", "Reverb High Cut", "HIGH CUT", "Reverb", 1000.0f, 20000.0f, 12000.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::ReverbMod,    "reverb_mod",    "Reverb Modulation", "MOD", "Reverb", 0.0f, 1.0f, 0.3f, L, PUnit::Percent, AG);
    b.F (pid::ReverbMix,    "reverb_mix",    "Reverb Mix",    "MIX",    "Reverb", 0.0f, 1.0f, 0.25f, L, PUnit::Percent, AG);

    // ---- EQ -------------------------------------------------------------------------------
    b.B (pid::EqOn,         "eq_on",         "EQ On",         "EQ",     "EQ", false, A);
    b.F (pid::EqLowFreq,    "eq_low_freq",   "EQ Low Frequency",  "LOW FREQ",  "EQ", 30.0f, 1000.0f, 120.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::EqLowGain,    "eq_low_gain",   "EQ Low Gain",       "LOW GAIN",  "EQ", -18.0f, 18.0f, 0.0f, L, PUnit::Db, AG);
    b.F (pid::EqMidFreq,    "eq_mid_freq",   "EQ Mid Frequency",  "MID FREQ",  "EQ", 100.0f, 10000.0f, 1000.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::EqMidGain,    "eq_mid_gain",   "EQ Mid Gain",       "MID GAIN",  "EQ", -18.0f, 18.0f, 0.0f, L, PUnit::Db, AG);
    b.F (pid::EqMidQ,       "eq_mid_q",      "EQ Mid Q",          "MID Q",     "EQ", 0.2f, 10.0f, 1.0f, PMap::Exp, PUnit::None, AG);
    b.F (pid::EqHighFreq,   "eq_high_freq",  "EQ High Frequency", "HIGH FREQ", "EQ", 1000.0f, 20000.0f, 6000.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::EqHighGain,   "eq_high_gain",  "EQ High Gain",      "HIGH GAIN", "EQ", -18.0f, 18.0f, 0.0f, L, PUnit::Db, AG);

    // ---- effect filter --------------------------------------------------------------------
    b.B (pid::FxfOn,        "fxf_on",        "FX Filter On",  "FILTER", "FX Filter", false, A);
    b.C (pid::FxfType,      "fxf_type",      "FX Filter Type", "TYPE",  "FX Filter", filterTypeChoices(), 0, A);
    b.F (pid::FxfCutoff,    "fxf_cutoff",    "FX Filter Cutoff", "CUTOFF", "FX Filter", 20.0f, 20000.0f, 2000.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::FxfRes,       "fxf_res",       "FX Filter Resonance", "RES", "FX Filter", 0.0f, 1.0f, 0.15f, L, PUnit::Percent, AG);
    b.F (pid::FxfDrive,     "fxf_drive",     "FX Filter Drive", "DRIVE", "FX Filter", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::FxfMorph,     "fxf_morph",     "FX Filter Morph", "MORPH", "FX Filter", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::FxfMix,       "fxf_mix",       "FX Filter Mix",  "MIX",   "FX Filter", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);

    // ---- hyper / dimension ----------------------------------------------------------------
    b.B (pid::HyperOn,      "hyper_on",      "Hyper On",      "HYPER",  "Hyper", false, A);
    b.F (pid::HyperRate,    "hyper_rate",    "Hyper Rate",    "RATE",   "Hyper", 0.0f, 1.0f, 0.4f, L, PUnit::Percent, AG);
    b.F (pid::HyperDetune,  "hyper_detune",  "Hyper Detune",  "DETUNE", "Hyper", 0.0f, 1.0f, 0.3f, L, PUnit::Percent, AG);
    b.I (pid::HyperVoices,  "hyper_voices",  "Hyper Voices",  "VOICES", "Hyper", 1, 7, 4, PUnit::Voices, A);
    b.F (pid::HyperDimension, "hyper_dimension", "Hyper Dimension", "DIMENSION", "Hyper", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::HyperMix,     "hyper_mix",     "Hyper Mix",     "MIX",    "Hyper", 0.0f, 1.0f, 0.4f, L, PUnit::Percent, AG);

    // ---- oscillators ----------------------------------------------------------------------
    for (int o = 0; o < kNumOscs; ++o)
    {
        const std::string letter (1, (char) ('A' + o));
        const std::string pre = "osc" + letter + "_";
        const std::string g = "Osc " + letter;
        auto id = [o] (int p) { return oscParam (o, p); };

        b.B (id (OscP::On),        pre + "on",        g + " On",        "ON",     g, o == 0, A);
        b.C (id (OscP::Type),      pre + "type",      g + " Type",      "TYPE",   g, { "Wavetable", "Sample", "Granular" }, 0, 0);
        b.F (id (OscP::Level),     pre + "level",     g + " Level",     "LEVEL",  g, 0.0f, 1.0f, 0.8f, L, PUnit::Percent, AV);
        b.F (id (OscP::Pan),       pre + "pan",       g + " Pan",       "PAN",    g, -1.0f, 1.0f, 0.0f, L, PUnit::Pan, AV);
        b.I (id (OscP::Octave),    pre + "octave",    g + " Octave",    "OCT",    g, -4, 4, 0, PUnit::Octaves, A);
        b.I (id (OscP::Semi),      pre + "semi",      g + " Semitone",  "SEMI",   g, -12, 12, 0, PUnit::Semis, A);
        b.F (id (OscP::Fine),      pre + "fine",      g + " Fine",      "FINE",   g, -100.0f, 100.0f, 0.0f, L, PUnit::Cents, AV);
        b.F (id (OscP::Coarse),    pre + "coarse",    g + " Coarse Pitch", "PITCH", g, -48.0f, 48.0f, 0.0f, L, PUnit::Semis, AV);
        b.F (id (OscP::Pos),       pre + "pos",       g + " Position",  "POSITION", g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.C (id (OscP::WarpMode),  pre + "warp_mode", g + " Warp Mode", "WARP",   g,
             { "Off", "Sync", "Sync Smooth", "Bend +", "Bend -", "Bend +/-", "PWM", "Asym", "Mirror", "Flip", "Quantize" }, 0, A);
        b.F (id (OscP::Warp),      pre + "warp",      g + " Warp",      "WARP",   g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.C (id (OscP::XmodMode),  pre + "xmod_mode", g + " Cross Mod Mode", "X-MOD", g, { "Off", "FM", "AM", "RM" }, 0, A);
        b.C (id (OscP::XmodSrc),   pre + "xmod_src",  g + " Cross Mod Source", "FROM", g,
             { "Osc A", "Osc B", "Osc C", "Sub", "Noise" }, (o + 1) % kNumOscs, A);
        b.F (id (OscP::Xmod),      pre + "xmod",      g + " Cross Mod", "X-MOD",  g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.I (id (OscP::UniVoices), pre + "uni_voices", g + " Unison Voices", "UNISON", g, 1, kMaxUnison, 1, PUnit::Voices, A);
        b.F (id (OscP::UniDetune), pre + "uni_detune", g + " Unison Detune", "DETUNE", g, 0.0f, 1.0f, 0.25f, L, PUnit::Percent, AV);
        b.F (id (OscP::UniBlend),  pre + "uni_blend",  g + " Unison Blend",  "BLEND",  g, 0.0f, 1.0f, 0.7f, L, PUnit::Percent, AV);
        b.F (id (OscP::UniWidth),  pre + "uni_width",  g + " Unison Width",  "WIDTH",  g, 0.0f, 1.0f, 0.9f, L, PUnit::Percent, AV);
        b.F (id (OscP::Phase),     pre + "phase",     g + " Phase",     "PHASE",  g, 0.0f, 1.0f, 0.0f, L, PUnit::Degrees, A);
        b.F (id (OscP::PhaseRand), pre + "phase_rand", g + " Random Phase", "RANDOM", g, 0.0f, 1.0f, 1.0f, L, PUnit::Percent, A);
        b.F (id (OscP::FilterBal), pre + "filter_bal", g + " Filter Balance", "F1 / F2", g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.B (id (OscP::Direct),    pre + "direct",    g + " Direct Out", "DIRECT", g, false, A);
        b.B (id (OscP::KeyTrack),  pre + "keytrack",  g + " Key Track", "KEY TRACK", g, true, A);

        b.C (id (OscP::SmpLoop),      pre + "smp_loop",       g + " Sample Loop",       "LOOP",   g, { "One Shot", "Loop", "Ping Pong" }, 1, A);
        b.F (id (OscP::SmpLoopStart), pre + "smp_loop_start", g + " Sample Loop Start", "LOOP START", g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.F (id (OscP::SmpLoopEnd),   pre + "smp_loop_end",   g + " Sample Loop End",   "LOOP END",   g, 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AV);
        b.F (id (OscP::SmpXfade),     pre + "smp_xfade",      g + " Sample Crossfade",  "X-FADE", g, 0.0f, 1.0f, 0.1f, L, PUnit::Percent, A);
        b.B (id (OscP::SmpReverse),   pre + "smp_reverse",    g + " Sample Reverse",    "REVERSE", g, false, A);
        b.I (id (OscP::SmpRoot),      pre + "smp_root",       g + " Sample Root Note",  "ROOT",   g, 0, 127, 60, PUnit::Note, 0);

        b.F (id (OscP::GrnSize),      pre + "grn_size",       g + " Grain Size",        "SIZE",    g, 0.005f, 1.0f, 0.12f, PMap::Exp, PUnit::Seconds, AV);
        b.F (id (OscP::GrnDensity),   pre + "grn_density",    g + " Grain Density",     "DENSITY", g, 1.0f, 200.0f, 25.0f, PMap::Exp, PUnit::PerSecond, AV);
        b.F (id (OscP::GrnSpray),     pre + "grn_spray",      g + " Grain Spray",       "SPRAY",   g, 0.0f, 1.0f, 0.1f, L, PUnit::Percent, AV);
        b.F (id (OscP::GrnPitchRand), pre + "grn_pitch_rand", g + " Grain Pitch Random", "PITCH RND", g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.F (id (OscP::GrnSpeed),     pre + "grn_speed",      g + " Grain Scan Speed",  "SCAN",    g, -2.0f, 2.0f, 0.0f, L, PUnit::Times, AV);
        b.F (id (OscP::GrnShape),     pre + "grn_shape",      g + " Grain Shape",       "SHAPE",   g, 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AV);
        b.F (id (OscP::GrnWidth),     pre + "grn_width",      g + " Grain Width",       "WIDTH",   g, 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AV);
        b.F (id (OscP::GrnReverse),   pre + "grn_reverse",    g + " Grain Reverse",     "REVERSE", g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
    }

    // ---- filters --------------------------------------------------------------------------
    for (int f = 0; f < kNumFilters; ++f)
    {
        const std::string n = std::to_string (f + 1);
        const std::string pre = "flt" + n + "_";
        const std::string g = "Filter " + n;
        auto id = [f] (int p) { return filterParam (f, p); };

        b.B (id (FltP::On),       pre + "on",       g + " On",        "ON",     g, false, A);
        b.C (id (FltP::Type),     pre + "type",     g + " Type",      "TYPE",   g, filterTypeChoices(), f == 0 ? FilterType::LP24 : FilterType::HP12, A);
        b.F (id (FltP::Cutoff),   pre + "cutoff",   g + " Cutoff",    "CUTOFF", g, 20.0f, 20000.0f, f == 0 ? 2000.0f : 200.0f, PMap::Exp, PUnit::Hz, AV);
        b.F (id (FltP::Res),      pre + "res",      g + " Resonance", "RES",    g, 0.0f, 1.0f, 0.15f, L, PUnit::Percent, AV);
        b.F (id (FltP::Drive),    pre + "drive",    g + " Drive",     "DRIVE",  g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.F (id (FltP::Morph),    pre + "morph",    g + " Morph",     "MORPH",  g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.F (id (FltP::KeyTrack), pre + "keytrack", g + " Key Track", "KEY TRK", g, -1.0f, 1.0f, 0.0f, L, PUnit::BiPercent, AV);
        b.F (id (FltP::Mix),      pre + "mix",      g + " Mix",       "MIX",    g, 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AV);
        b.F (id (FltP::Level),    pre + "level",    g + " Level",     "LEVEL",  g, -24.0f, 12.0f, 0.0f, L, PUnit::Db, AV);
        b.F (id (FltP::Pan),      pre + "pan",      g + " Pan",       "PAN",    g, -1.0f, 1.0f, 0.0f, L, PUnit::Pan, AV);
    }

    // ---- envelopes ------------------------------------------------------------------------
    for (int e = 0; e < kNumEnvs; ++e)
    {
        const std::string n = std::to_string (e + 1);
        const std::string pre = "env" + n + "_";
        const std::string g = "Env " + n;
        auto id = [e] (int p) { return envParam (e, p); };
        const bool amp = (e == 0);

        b.F (id (EnvP::Delay),    pre + "delay",    g + " Delay",    "DELAY",   g, 0.0f, 4.0f, 0.0f, PMap::Pow3, PUnit::Seconds, AV);
        b.F (id (EnvP::Attack),   pre + "attack",   g + " Attack",   "ATTACK",  g, 0.0f, 20.0f, 0.001f, PMap::Pow4, PUnit::Seconds, AV);
        b.F (id (EnvP::Hold),     pre + "hold",     g + " Hold",     "HOLD",    g, 0.0f, 10.0f, 0.0f, PMap::Pow4, PUnit::Seconds, AV);
        b.F (id (EnvP::Decay),    pre + "decay",    g + " Decay",    "DECAY",   g, 0.0f, 20.0f, amp ? 0.6f : 0.4f, PMap::Pow4, PUnit::Seconds, AV);
        b.F (id (EnvP::Sustain),  pre + "sustain",  g + " Sustain",  "SUSTAIN", g, 0.0f, 1.0f, amp ? 1.0f : 0.0f, L, PUnit::Percent, AV);
        b.F (id (EnvP::Release),  pre + "release",  g + " Release",  "RELEASE", g, 0.0f, 20.0f, amp ? 0.06f : 0.25f, PMap::Pow4, PUnit::Seconds, AV);
        b.F (id (EnvP::AtkCurve), pre + "atk_curve", g + " Attack Curve",  "A CURVE", g, -1.0f, 1.0f, 0.0f, L, PUnit::BiPercent, A);
        b.F (id (EnvP::DecCurve), pre + "dec_curve", g + " Decay Curve",   "D CURVE", g, -1.0f, 1.0f, -0.45f, L, PUnit::BiPercent, A);
        b.F (id (EnvP::RelCurve), pre + "rel_curve", g + " Release Curve", "R CURVE", g, -1.0f, 1.0f, -0.45f, L, PUnit::BiPercent, A);
    }

    // ---- LFOs -----------------------------------------------------------------------------
    for (int l = 0; l < kNumLfos; ++l)
    {
        const std::string n = std::to_string (l + 1);
        const std::string pre = "lfo" + n + "_";
        const std::string g = "LFO " + n;
        auto id = [l] (int p) { return lfoParam (l, p); };

        b.C (id (LfoP::Type),   pre + "type",   g + " Type",   "TYPE",   g, { "Shape", "Sample & Hold", "Smooth Random" }, 0, A);
        b.B (id (LfoP::Sync),   pre + "sync",   g + " Sync",   "SYNC",   g, true, A);
        b.F (id (LfoP::Rate),   pre + "rate",   g + " Rate",   "RATE",   g, 0.01f, 100.0f, 2.0f, PMap::Exp, PUnit::Hz, AV);
        b.C (id (LfoP::Div),    pre + "div",    g + " Division", "RATE", g, divisionChoices(), 8, A);
        b.C (id (LfoP::Mode),   pre + "mode",   g + " Mode",   "MODE",   g, { "Free", "Trigger", "One Shot" }, 1, A);
        b.F (id (LfoP::Phase),  pre + "phase",  g + " Phase",  "PHASE",  g, 0.0f, 1.0f, 0.0f, L, PUnit::Degrees, A);
        b.F (id (LfoP::Delay),  pre + "delay",  g + " Delay",  "DELAY",  g, 0.0f, 5.0f, 0.0f, PMap::Pow3, PUnit::Seconds, A);
        b.F (id (LfoP::Fade),   pre + "fade",   g + " Fade In", "FADE IN", g, 0.0f, 5.0f, 0.0f, PMap::Pow3, PUnit::Seconds, A);
        b.F (id (LfoP::Smooth), pre + "smooth", g + " Smooth", "SMOOTH", g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
    }

    // ---- step sequencers ------------------------------------------------------------------
    for (int q = 0; q < kNumSeqs; ++q)
    {
        const std::string n = std::to_string (q + 1);
        const std::string pre = "seq" + n + "_";
        const std::string g = "Seq " + n;
        auto id = [q] (int p) { return seqParam (q, p); };

        b.I (id (SeqP::Steps), pre + "steps", g + " Steps",     "STEPS",     g, 1, kMaxSeqSteps, 16, PUnit::None, A);
        b.B (id (SeqP::Sync),  pre + "sync",  g + " Sync",      "SYNC",      g, true, A);
        b.F (id (SeqP::Rate),  pre + "rate",  g + " Rate",      "RATE",      g, 0.01f, 50.0f, 4.0f, PMap::Exp, PUnit::Hz, AV);
        b.C (id (SeqP::Div),   pre + "div",   g + " Division",  "RATE",      g, divisionChoices(), 14, A);
        b.C (id (SeqP::Mode),  pre + "mode",  g + " Mode",      "MODE",      g, { "Free", "Trigger", "One Shot", "Per Note" }, 0, A);
        b.C (id (SeqP::Dir),   pre + "dir",   g + " Order",     "ORDER",     g, { "Forward", "Backward", "Ping Pong", "Random" }, 0, A);
        b.F (id (SeqP::Glide), pre + "glide", g + " Glide",     "GLIDE",     g, 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AV);
        b.F (id (SeqP::Swing), pre + "swing", g + " Swing",     "SWING",     g, 0.0f, 0.75f, 0.0f, L, PUnit::Percent, AV);
        b.I (id (SeqP::Start), pre + "start", g + " Start",     "START",     g, 1, kMaxSeqSteps, 1, PUnit::None, A);
    }

    // ---- the effects that came with the rack (1.2) ---------------------------------------------
    b.B (pid::StereoOn,     "stereo_on",     "Stereo On",     "STEREO", "Stereo", false, A);
    b.F (pid::StereoWidth,  "stereo_width",  "Stereo Width",  "WIDTH",  "Stereo", 0.0f, 2.0f, 1.0f, L, PUnit::Percent, AG);
    b.F (pid::StereoMono,   "stereo_mono",   "Stereo Mono Below", "MONO BELOW", "Stereo", 0.0f, 500.0f, 0.0f, PMap::Pow2, PUnit::Hz, AG);
    b.F (pid::StereoPan,    "stereo_pan",    "Stereo Pan",    "PAN",    "Stereo", -1.0f, 1.0f, 0.0f, L, PUnit::Pan, AG);
    b.F (pid::StereoOut,    "stereo_out",    "Stereo Output", "OUTPUT", "Stereo", -24.0f, 12.0f, 0.0f, L, PUnit::Db, AG);

    b.B (pid::TremOn,       "trem_on",       "Tremolo On",    "TREMOLO", "Tremolo", false, A);
    b.B (pid::TremSync,     "trem_sync",     "Tremolo Sync",  "SYNC",   "Tremolo", true, A);
    b.F (pid::TremRate,     "trem_rate",     "Tremolo Rate",  "RATE",   "Tremolo", 0.1f, 20.0f, 4.0f, PMap::Exp, PUnit::Hz, AG);
    b.C (pid::TremDiv,      "trem_div",      "Tremolo Division", "RATE", "Tremolo", divisionChoices(), 11, A);
    b.F (pid::TremDepth,    "trem_depth",    "Tremolo Depth", "DEPTH",  "Tremolo", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::TremShape,    "trem_shape",    "Tremolo Shape", "SHAPE",  "Tremolo", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::TremStereo,   "trem_stereo",   "Tremolo Stereo", "STEREO", "Tremolo", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);

    b.B (pid::RotOn,        "rot_on",        "Rotary On",     "ROTARY", "Rotary", false, A);
    b.C (pid::RotSpeed,     "rot_speed",     "Rotary Speed",  "SPEED",  "Rotary", { "Slow", "Fast" }, 0, A);
    b.F (pid::RotAccel,     "rot_accel",     "Rotary Acceleration", "ACCEL", "Rotary", 0.2f, 5.0f, 1.5f, PMap::Exp, PUnit::Seconds, AG);
    b.F (pid::RotBalance,   "rot_balance",   "Rotary Balance", "BALANCE", "Rotary", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::RotDepth,     "rot_depth",     "Rotary Depth",  "DEPTH",  "Rotary", 0.0f, 1.0f, 0.6f, L, PUnit::Percent, AG);
    b.F (pid::RotDrive,     "rot_drive",     "Rotary Drive",  "DRIVE",  "Rotary", 0.0f, 1.0f, 0.2f, L, PUnit::Percent, AG);
    b.F (pid::RotMix,       "rot_mix",       "Rotary Mix",    "MIX",    "Rotary", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);

    b.B (pid::TapeOn,       "tape_on",       "Tape On",       "TAPE",   "Tape", false, A);
    b.F (pid::TapeWow,      "tape_wow",      "Tape Wow",      "WOW",    "Tape", 0.0f, 1.0f, 0.3f, L, PUnit::Percent, AG);
    b.F (pid::TapeFlutter,  "tape_flutter",  "Tape Flutter",  "FLUTTER", "Tape", 0.0f, 1.0f, 0.2f, L, PUnit::Percent, AG);
    b.F (pid::TapeSat,      "tape_sat",      "Tape Saturation", "SATURATE", "Tape", 0.0f, 1.0f, 0.3f, L, PUnit::Percent, AG);
    b.F (pid::TapeHiss,     "tape_hiss",     "Tape Hiss",     "HISS",   "Tape", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::TapeAge,      "tape_age",      "Tape Age",      "AGE",    "Tape", 0.0f, 1.0f, 0.2f, L, PUnit::Percent, AG);
    b.F (pid::TapeMix,      "tape_mix",      "Tape Mix",      "MIX",    "Tape", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);

    b.B (pid::LofiOn,       "lofi_on",       "Lo-fi On",      "LO-FI",  "Lo-fi", false, A);
    b.F (pid::LofiRate,     "lofi_rate",     "Lo-fi Rate",    "RATE",   "Lo-fi", 1000.0f, 48000.0f, 12000.0f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::LofiBits,     "lofi_bits",     "Lo-fi Bits",    "BITS",   "Lo-fi", 2.0f, 16.0f, 10.0f, L, PUnit::None, AG);
    b.F (pid::LofiJitter,   "lofi_jitter",   "Lo-fi Jitter",  "JITTER", "Lo-fi", 0.0f, 1.0f, 0.1f, L, PUnit::Percent, AG);
    b.F (pid::LofiCrackle,  "lofi_crackle",  "Lo-fi Crackle", "CRACKLE", "Lo-fi", 0.0f, 1.0f, 0.2f, L, PUnit::Percent, AG);
    b.F (pid::LofiTone,     "lofi_tone",     "Lo-fi Tone",    "TONE",   "Lo-fi", 0.0f, 1.0f, 0.6f, L, PUnit::Percent, AG);
    b.F (pid::LofiMix,      "lofi_mix",      "Lo-fi Mix",     "MIX",    "Lo-fi", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);

    b.B (pid::TransOn,      "trans_on",      "Transient On",  "TRANSIENT", "Transient", false, A);
    b.F (pid::TransAttack,  "trans_attack",  "Transient Attack", "ATTACK", "Transient", -1.0f, 1.0f, 0.0f, L, PUnit::BiPercent, AG);
    b.F (pid::TransSustain, "trans_sustain", "Transient Sustain", "SUSTAIN", "Transient", -1.0f, 1.0f, 0.0f, L, PUnit::BiPercent, AG);
    b.F (pid::TransSpeed,   "trans_speed",   "Transient Speed", "SPEED", "Transient", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::TransOut,     "trans_out",     "Transient Output", "OUTPUT", "Transient", -24.0f, 12.0f, 0.0f, L, PUnit::Db, AG);
    b.F (pid::TransMix,     "trans_mix",     "Transient Mix", "MIX",    "Transient", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);

    b.B (pid::ShiftOn,      "shift_on",      "Shifter On",    "SHIFTER", "Shifter", false, A);
    b.C (pid::ShiftMode,    "shift_mode",    "Shifter Mode",  "MODE",   "Shifter", { "Shift", "Ring" }, 0, A);
    b.F (pid::ShiftFreq,    "shift_freq",    "Shifter Frequency", "FREQ", "Shifter", -2000.0f, 2000.0f, 0.0f, PMap::BiPow3, PUnit::Hz, AG);
    b.F (pid::ShiftFb,      "shift_fb",      "Shifter Feedback", "FEEDBACK", "Shifter", 0.0f, 0.95f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::ShiftStereo,  "shift_stereo",  "Shifter Stereo", "STEREO", "Shifter", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::ShiftMix,     "shift_mix",     "Shifter Mix",   "MIX",    "Shifter", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);

    b.B (pid::PitchOn,      "pitch_on",      "Pitch On",      "PITCH",  "Pitch", false, A);
    b.I (pid::PitchSemis,   "pitch_semis",   "Pitch Semitones", "SEMI", "Pitch", -24, 24, 12, PUnit::Semis, A);
    b.F (pid::PitchFine,    "pitch_fine",    "Pitch Fine",    "FINE",   "Pitch", -100.0f, 100.0f, 0.0f, L, PUnit::Cents, AG);
    b.F (pid::PitchGrain,   "pitch_grain",   "Pitch Grain",   "GRAIN",  "Pitch", 10.0f, 200.0f, 60.0f, PMap::Pow2, PUnit::Ms, AG);
    b.F (pid::PitchFb,      "pitch_fb",      "Pitch Feedback", "FEEDBACK", "Pitch", 0.0f, 0.95f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::PitchTone,    "pitch_tone",    "Pitch Tone",    "TONE",   "Pitch", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);
    b.F (pid::PitchMix,     "pitch_mix",     "Pitch Mix",     "MIX",    "Pitch", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);

    b.B (pid::VowelOn,      "vowel_on",      "Vowel On",      "VOWEL",  "Vowel", false, A);
    b.F (pid::VowelVowel,   "vowel_vowel",   "Vowel Position", "A E I O U", "Vowel", 0.0f, 4.0f, 0.0f, L, PUnit::None, AG);
    b.F (pid::VowelShift,   "vowel_shift",   "Vowel Shift",   "SHIFT",  "Vowel", -12.0f, 12.0f, 0.0f, L, PUnit::Semis, AG);
    b.F (pid::VowelRes,     "vowel_res",     "Vowel Resonance", "RES",  "Vowel", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::VowelRate,    "vowel_rate",    "Vowel Motion Rate", "RATE", "Vowel", 0.02f, 10.0f, 0.5f, PMap::Exp, PUnit::Hz, AG);
    b.F (pid::VowelDepth,   "vowel_depth",   "Vowel Motion Depth", "DEPTH", "Vowel", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::VowelFollow,  "vowel_follow",  "Vowel Follow",  "FOLLOW", "Vowel", -1.0f, 1.0f, 0.0f, L, PUnit::BiPercent, AG);
    b.F (pid::VowelMix,     "vowel_mix",     "Vowel Mix",     "MIX",    "Vowel", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);

    b.B (pid::GrainOn,      "grain_on",      "Grains On",     "GRAINS", "Grains", false, A);
    b.B (pid::GrainSync,    "grain_sync",    "Grains Sync",   "SYNC",   "Grains", false, A);
    b.F (pid::GrainTime,    "grain_time",    "Grains Time",   "TIME",   "Grains", 10.0f, 2000.0f, 250.0f, PMap::Pow2, PUnit::Ms, AG);
    b.C (pid::GrainDiv,     "grain_div",     "Grains Division", "TIME", "Grains", divisionChoices(), 11, A);
    b.F (pid::GrainSize,    "grain_size",    "Grains Size",   "SIZE",   "Grains", 10.0f, 500.0f, 80.0f, PMap::Pow2, PUnit::Ms, AG);
    b.F (pid::GrainDensity, "grain_density", "Grains Density", "DENSITY", "Grains", 1.0f, 60.0f, 12.0f, PMap::Exp, PUnit::PerSecond, AG);
    b.F (pid::GrainPitch,   "grain_pitch",   "Grains Pitch",  "PITCH",  "Grains", -24.0f, 24.0f, 0.0f, L, PUnit::Semis, AG);
    b.F (pid::GrainSpray,   "grain_spray",   "Grains Spray",  "SPRAY",  "Grains", 0.0f, 1.0f, 0.3f, L, PUnit::Percent, AG);
    b.F (pid::GrainFb,      "grain_fb",      "Grains Feedback", "FEEDBACK", "Grains", 0.0f, 0.9f, 0.3f, L, PUnit::Percent, AG);
    b.B (pid::GrainFreeze,  "grain_freeze",  "Grains Freeze", "FREEZE", "Grains", false, A);
    b.F (pid::GrainMix,     "grain_mix",     "Grains Mix",    "MIX",    "Grains", 0.0f, 1.0f, 0.4f, L, PUnit::Percent, AG);

    b.B (pid::StutOn,       "stut_on",       "Stutter On",    "STUTTER", "Stutter", false, A);
    b.C (pid::StutDiv,      "stut_div",      "Stutter Length", "LENGTH", "Stutter", divisionChoices(), 14, A);
    b.F (pid::StutChance,   "stut_chance",   "Stutter Chance", "CHANCE", "Stutter", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.I (pid::StutRepeats,  "stut_repeats",  "Stutter Repeats", "REPEATS", "Stutter", 2, 16, 4, PUnit::None, A);
    b.F (pid::StutDecay,    "stut_decay",    "Stutter Decay", "DECAY",  "Stutter", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::StutPitch,    "stut_pitch",    "Stutter Pitch Drop", "DROP", "Stutter", 0.0f, 1.0f, 0.0f, L, PUnit::Percent, AG);
    b.F (pid::StutMix,      "stut_mix",      "Stutter Mix",   "MIX",    "Stutter", 0.0f, 1.0f, 1.0f, L, PUnit::Percent, AG);

    b.B (pid::ResoOn,       "reso_on",       "Resonator On",  "RESONATOR", "Resonator", false, A);
    b.C (pid::ResoFollow,   "reso_follow",   "Resonator Follow", "FOLLOW", "Resonator", { "Keys", "Fixed" }, 0, A);
    b.I (pid::ResoNote,     "reso_note",     "Resonator Note", "NOTE",  "Resonator", 24, 96, 48, PUnit::Note, A);
    b.C (pid::ResoChord,    "reso_chord",    "Resonator Chord", "CHORD", "Resonator", { "Unison", "Octave", "Fifth", "Major", "Minor", "Sus" }, 1, A);
    b.F (pid::ResoDecay,    "reso_decay",    "Resonator Decay", "DECAY", "Resonator", 0.05f, 10.0f, 1.5f, PMap::Exp, PUnit::Seconds, AG);
    b.F (pid::ResoBright,   "reso_bright",   "Resonator Brightness", "BRIGHT", "Resonator", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);
    b.F (pid::ResoMix,      "reso_mix",      "Resonator Mix", "MIX",    "Resonator", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);

    b.B (pid::SpecOn,       "spec_on",       "Spectral On",   "SPECTRAL", "Spectral", false, A);
    b.F (pid::SpecBlur,     "spec_blur",     "Spectral Blur", "BLUR",   "Spectral", 0.0f, 1.0f, 0.3f, L, PUnit::Percent, AG);
    b.B (pid::SpecFreeze,   "spec_freeze",   "Spectral Freeze", "FREEZE", "Spectral", false, A);
    b.F (pid::SpecTilt,     "spec_tilt",     "Spectral Tilt", "TILT",   "Spectral", -1.0f, 1.0f, 0.0f, L, PUnit::BiPercent, AG);
    b.F (pid::SpecShift,    "spec_shift",    "Spectral Shift", "SHIFT", "Spectral", -12.0f, 12.0f, 0.0f, L, PUnit::Semis, AG);
    b.F (pid::SpecMix,      "spec_mix",      "Spectral Mix",  "MIX",    "Spectral", 0.0f, 1.0f, 0.5f, L, PUnit::Percent, AG);

    // ---- added in 1.2 (see ParamInfo::since) --------------------------------------------------
    for (int o = 0; o < kNumOscs; ++o)
        b.t[(size_t) oscParam (o, OscP::Direct)].since = 2;
    for (int q = 0; q < kNumSeqs; ++q)
        for (int p = 0; p < SeqP::Count; ++p)
            b.t[(size_t) seqParam (q, p)].since = 2;
    for (int m = 4; m < kNumMacros; ++m)                             // macros 5 to 8
        b.t[(size_t) (pid::Macro1 + m)].since = 2;
    for (int id = pid::StereoOn; id < pid::Count; ++id)
        b.t[(size_t) id].since = 2;

    return std::move (b.t);
}
} // namespace

// ---------------------------------------------------------------------------------------------
const std::vector<ParamInfo>& paramTable()
{
    static const std::vector<ParamInfo> table = buildTable();
    return table;
}

int findParam (const std::string& stringId)
{
    static const std::unordered_map<std::string, int> index = []
    {
        std::unordered_map<std::string, int> m;
        const auto& t = paramTable();
        for (size_t i = 0; i < t.size(); ++i)
            m.emplace (t[i].id, (int) i);
        return m;
    }();

    const auto it = index.find (stringId);
    return it == index.end() ? -1 : it->second;
}

ParamValues::ParamValues()
{
    const auto& t = paramTable();
    for (int i = 0; i < kNumParams; ++i)
        v[i] = t[(size_t) i].def;
}

} // namespace cno
