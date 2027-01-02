// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

#include "SoundSpec.h"

#include "Plugin/NameRules.h"
#include "Plugin/SafeJson.h"

#include "Engine/TextureFactory.h"
#include "Engine/WavetableFactory.h"

#include <cstdio>
#include <cstdlib>
#include <map>

namespace cnoidal::assist
{

namespace
{
    using cno::ParamInfo;
    using cno::PType;
    using cno::PUnit;

    juce::var object()                                                   { return juce::var (new juce::DynamicObject()); }
    void set (juce::var& obj, const juce::String& key, const juce::var& value)  { obj.getDynamicObject()->setProperty (juce::Identifier (key), value); }

    // ---- which settings the model is offered ------------------------------------------------
    // Left out: the level (set by measurement after every reply), things that describe the
    // player's setup rather than the sound, and the macro knobs' own positions.
    bool isOffered (const std::string& id)
    {
        static const char* const hidden[] = { "master_volume", "master_tune", "limiter_on", "oversample", "mpe_on", "mpe_bend",
                                              "macro1", "macro2", "macro3", "macro4", "macro5", "macro6", "macro7", "macro8" };
        for (const auto* h : hidden)
            if (id == h) return false;
        return id.compare (0, 3, "seq") != 0;        // the step sequencers: the model is not taught them yet
    }

    // The modulation sources the model may use: not the step sequencers, which it cannot draw, and
    // not macros 5 to 8 (it is taught to give a sound two to four macros, from the first four).
    bool isOfferedSource (int s)
    {
        return s > cno::ModSrc::None && s < cno::ModSrc::Count && s != cno::ModSrc::Seq1 && s != cno::ModSrc::Seq2
            && ! (s >= cno::ModSrc::Macro5 && s <= cno::ModSrc::Macro8);
    }

    // ---- modules that come in several identical copies --------------------------------------
    struct Family
    {
        const char* placeholder;
        const char* title;
        std::vector<std::string> prefixes;
    };

    const std::vector<Family>& families()
    {
        static const std::vector<Family> list = {
            { "osc?_", "OSCILLATORS: three alike. Replace ? with A, B or C.", { "oscA_", "oscB_", "oscC_" } },
            { "flt?_", "FILTERS: two alike. Replace ? with 1 or 2.", { "flt1_", "flt2_" } },
            { "env?_", "ENVELOPES: four alike. Replace ? with 1, 2, 3 or 4. Envelope 1 is the amp envelope.", { "env1_", "env2_", "env3_", "env4_" } },
            { "lfo?_", "LFOS: four alike. Replace ? with 1, 2, 3 or 4.", { "lfo1_", "lfo2_", "lfo3_", "lfo4_" } } };
        return list;
    }

    const Family* familyOf (const std::string& id)
    {
        for (const auto& f : families())
            for (const auto& p : f.prefixes)
                if (id.compare (0, p.size(), p) == 0) return &f;
        return nullptr;
    }

    // ---- numbers and values as text -------------------------------------------------------
    juce::String shortNumber (double v)
    {
        const double a = std::abs (v);
        juce::String s (v, a >= 100.0 ? 1 : (a >= 1.0 ? 3 : 5));
        if (s.containsChar ('.'))
        {
            while (s.endsWithChar ('0')) s = s.dropLastCharacters (1);
            if (s.endsWithChar ('.'))    s = s.dropLastCharacters (1);
        }
        return s == "-0" ? juce::String ("0") : s;
    }

    // The shortest decimal that reads back as exactly the same float (as preset files use).
    double shortest (float v)
    {
        if (! std::isfinite (v)) return 0.0;
        char buf[40];
        for (int precision = 1; precision <= 9; ++precision)
        {
            std::snprintf (buf, sizeof (buf), "%.*g", precision, (double) v);
            if (juce::exactlyEqual ((float) std::strtod (buf, nullptr), v)) break;
        }
        return std::strtod (buf, nullptr);
    }

    // A number as the model should read and write it: six figures, so 700 and not 699.99994.
    double sixFigures (float v)
    {
        if (! std::isfinite (v)) return 0.0;
        char buf[40];
        std::snprintf (buf, sizeof (buf), "%.6g", (double) v);
        return std::strtod (buf, nullptr);
    }

    juce::String jsonText (const juce::String& text)                       { return juce::JSON::toString (juce::var (text)); }

    // ---- route depths in musical units ------------------------------------------------------
    // A route's depth is kept as a fraction of its destination's whole range, added where the
    // knob stands in the 0-to-1 space it turns through. On a setting spaced in octaves (a cutoff,
    // a rate: any frequency on an exponential scale) or in semitones or cents (a pitch), that
    // fraction is the same musical interval wherever the setting stands, so the model writes and
    // reads the interval ("2 oct", "0.3 st", "10 cents") instead of doing the arithmetic. Every
    // other destination keeps the fraction.
    enum class Depth { Fraction, Octaves, Semitones, Cents };

    Depth depthUnit (const ParamInfo& p)
    {
        if (p.type != PType::Float) return Depth::Fraction;
        if (p.map == cno::PMap::Exp && p.unit == PUnit::Hz && p.min > 0.0f) return Depth::Octaves;
        if (p.map == cno::PMap::Linear && p.unit == PUnit::Semis)          return Depth::Semitones;
        if (p.map == cno::PMap::Linear && p.unit == PUnit::Cents)          return Depth::Cents;
        return Depth::Fraction;
    }

    // How many of its unit the destination's whole range spans.
    double unitsPerRange (const ParamInfo& p)
    {
        switch (depthUnit (p))
        {
            case Depth::Octaves:   return std::log2 ((double) p.max / (double) p.min);
            case Depth::Semitones:
            case Depth::Cents:     return (double) p.max - (double) p.min;
            case Depth::Fraction:  break;
        }
        return 1.0;
    }

    const char* depthUnitText (Depth d)
    {
        switch (d)
        {
            case Depth::Octaves:   return " oct";
            case Depth::Semitones: return " st";
            case Depth::Cents:     return " cents";
            case Depth::Fraction:  break;
        }
        return "";
    }

    // A depth as the model reads it: "1.8 oct", "-0.25 st", "12.5 cents", rounded to what can be
    // heard (and to no more decimals than a reply may write).
    juce::String depthText (const ParamInfo& p, double amount)
    {
        const Depth d = depthUnit (p);
        const double units = amount * unitsPerRange (p);
        juce::String s (units, d == Depth::Octaves ? 3 : (d == Depth::Semitones ? 2 : 1));
        if (s.containsChar ('.'))
        {
            while (s.endsWithChar ('0')) s = s.dropLastCharacters (1);
            if (s.endsWithChar ('.'))    s = s.dropLastCharacters (1);
        }
        return (s == "-0" ? juce::String ("0") : s) + depthUnitText (d);
    }

    // Whether text is one plain number: a sign or none, then digits with at most one point among
    // them. ("--2" would read as 0, and "1.2.3" as 1.2.)
    bool isPlainNumber (const juce::String& text)
    {
        int digits = 0, points = 0;
        for (int i = 0; i < text.length(); ++i)
        {
            if (juce::CharacterFunctions::isDigit (text[i]))   ++digits;
            else if (text[i] == '.')                            ++points;
            else if ((text[i] != '-' && text[i] != '+') || i > 0) return false;
        }
        return digits > 0 && points <= 1;
    }

    // A route's depth from a reply, as the fraction it is kept as. A number is that fraction
    // already. Text is a number and a unit, and any destination spaced in octaves, semitones or
    // cents takes any of the three (1 oct is 12 st is 1200 cents). False, with the reason, for
    // text that is neither, or a unit on a destination that takes a fraction.
    bool depthFrom (const juce::var& v, const ParamInfo& dest, double& amount, juce::String& why)
    {
        if (! v.isString())
        {
            // a number is the depth. Anything else (left out, null, a list, true, a number past
            // every range) used to read as 0, which removes the route, or as 1
            if (! (v.isInt() || v.isInt64() || v.isDouble()) || ! std::isfinite ((double) v))
            {
                const bool number = v.isInt() || v.isInt64() || v.isDouble();
                why = "a route to " + juce::String (dest.id) + " has no depth Cnoidal can read ("
                          + (v.isVoid() ? juce::String ("none given") : (number ? juce::String ("a number past every range") : juce::JSON::toString (v, true).substring (0, 40))) + ")";
                return false;
            }
            amount = juce::jlimit (-1.0, 1.0, (double) v);
            return true;
        }
        const juce::String text = v.toString().trim();
        const juce::String number = text.initialSectionContainingOnly ("+-0123456789.");
        const juce::String unit = text.substring (number.length()).trim().toLowerCase();
        const double value = number.getDoubleValue();
        if (! isPlainNumber (number) || ! std::isfinite (value))
        {
            why = "a route to " + juce::String (dest.id) + " has no depth Cnoidal can read (\"" + text + "\")";
            return false;
        }
        if (unit.isEmpty())
        {
            amount = juce::jlimit (-1.0, 1.0, value);
            return true;
        }

        double semitones = 0.0;
        if (juce::StringArray { "oct", "octave", "octaves" }.contains (unit))                          semitones = value * 12.0;
        else if (juce::StringArray { "st", "semi", "semis", "semitone", "semitones" }.contains (unit)) semitones = value;
        else if (juce::StringArray { "cents", "cent", "ct" }.contains (unit))                          semitones = value / 100.0;
        else
        {
            why = "a route to " + juce::String (dest.id) + " has a depth in a unit Cnoidal does not know (\"" + text + "\")";
            return false;
        }

        double native = 0.0;
        switch (depthUnit (dest))
        {
            case Depth::Octaves:   native = semitones / 12.0; break;
            case Depth::Semitones: native = semitones; break;
            case Depth::Cents:     native = semitones * 100.0; break;
            case Depth::Fraction:
                why = "a route to " + juce::String (dest.id) + " takes its depth as a fraction of the range, not \"" + text + "\"";
                return false;
        }
        amount = juce::jlimit (-1.0, 1.0, native / unitsPerRange (dest));
        return true;
    }

    juce::String valueText (const ParamInfo& p, float v)
    {
        switch (p.type)
        {
            case PType::Bool:   return v > 0.5f ? "true" : "false";
            case PType::Choice: return jsonText (p.choices[(size_t) juce::jlimit (0, (int) p.choices.size() - 1, juce::roundToInt (v))]);
            case PType::Int:    return juce::String (juce::roundToInt (v));
            case PType::Float:  break;
        }
        return shortNumber (v);
    }

    const char* unitText (const ParamInfo& p)
    {
        switch (p.unit)
        {
            case PUnit::Db:        return " dB";
            case PUnit::Hz:        return " Hz";
            case PUnit::Seconds:   return " seconds";
            case PUnit::Ms:        return " ms";
            case PUnit::Semis:     return " semitones";
            case PUnit::Cents:     return " cents";
            case PUnit::Octaves:   return " octaves";
            case PUnit::Ratio:     return " (ratio, as in 4 to 1)";
            case PUnit::Voices:    return " voices";
            case PUnit::Note:      return " (MIDI note, 60 is C3)";
            case PUnit::PerSecond: return " per second";
            case PUnit::Times:     return " times original speed";
            case PUnit::Degrees:   return " (fraction of a cycle)";
            case PUnit::Pan:       return " (left to right)";
            case PUnit::Percent:
            case PUnit::BiPercent:
            case PUnit::None:      break;
        }
        return "";
    }

    bool isDivisionList (const ParamInfo& p)
    {
        return p.type == PType::Choice && (int) p.choices.size() == cno::kNumDivisions && p.choices.front() == cno::divisionNames()[0];
    }

    bool isFilterTypeList (const ParamInfo& p)
    {
        return p.type == PType::Choice && (int) p.choices.size() == cno::FilterType::Count && p.choices.front() == "LP 12";
    }

    juce::String rangeText (const ParamInfo& p)
    {
        switch (p.type)
        {
            case PType::Bool:
                return "true or false";
            case PType::Choice:
            {
                if (isDivisionList (p))   return "a NOTE LENGTH";
                if (isFilterTypeList (p)) return "a FILTER TYPE";
                juce::StringArray names;
                for (const auto& c : p.choices) names.add (jsonText (c));
                return "one of " + names.joinIntoString (", ");
            }
            case PType::Int:
                return "whole number " + juce::String ((int) p.min) + " to " + juce::String ((int) p.max) + unitText (p);
            case PType::Float:
                break;
        }
        return shortNumber (p.min) + " to " + shortNumber (p.max) + unitText (p);
    }

    // What a setting is for, where its id does not say enough. Keys use the family placeholder.
    const char* hintFor (const std::string& shownId)
    {
        static const std::map<std::string, const char*> hints = {
            { "transpose",        "shifts the whole sound" },
            { "vel_sens",         "how much playing harder makes a note louder" },
            { "amp_level",        "volume of each voice; envelope 1 always shapes it" },
            { "voice_pan",        "modulate with keytrack or random to spread notes across the stereo field" },
            { "glide_time",       "time to slide from one note to the next" },
            { "glide_legato",     "glide only between overlapping notes" },
            { "filter_routing",   "1 is series (filter 1 runs into filter 2), 0 is parallel" },
            { "sub_octave",       "relative to the key" },
            { "sub_filter_bal",   "0 feeds filter 1, 1 feeds filter 2" },
            { "sub_direct",       "true sends the sub past both filters" },
            { "noise_color",      "negative is darker, positive brighter" },
            { "noise_filter_bal", "0 feeds filter 1, 1 feeds filter 2" },
            { "noise_direct",     "true sends the noise past both filters" },
            { "arp_gate",         "note length as a share of the step; short is plucky" },
            { "dist_drive",       "up to 36 dB of gain into the shaper. One note of a plain source arrives quiet: below about 0.5 "
                                  "Hard Clip and Wavefold leave it unchanged, and clear grit takes 0.6 to 0.9. Soft Clip, Tube "
                                  "and Tape colour gently from low settings" },
            { "dist_tone",        "lower is darker" },
            { "mb_depth",         "overall amount; 0.3 is already strong" },
            { "delay_sync",       "true: delay_div sets the time. false: delay_time does" },
            { "delay_fb",         "number of repeats" },
            { "reverb_damp",      "how quickly the highs of the tail die" },
            { "reverb_mod",       "slow movement inside the tail" },
            { "fxf_on",           "a third filter over the whole mix, after the voices" },
            { "hyper_on",         "a unison-style thickener over the whole mix" },
            { "hyper_dimension",  "wide stereo doubling" },
            { "osc?_on",          "an oscillator that is off makes no sound" },
            { "osc?_coarse",      "continuous pitch offset: the one to modulate for vibrato and pitch sweeps" },
            { "osc?_pos",         "wavetable position, sample start, or where grains are taken from" },
            { "osc?_warp",        "amount of the warp mode" },
            { "osc?_xmod_mode",   "how another source shapes this oscillator; FM needs this one to be a Wavetable" },
            { "osc?_xmod_src",    "that source must be switched on, but its level may be 0" },
            { "osc?_xmod",        "amount of cross modulation" },
            { "osc?_uni_voices",  "stacked copies" },
            { "osc?_uni_detune",  "pitch spread of the copies" },
            { "osc?_uni_blend",   "level of the detuned copies against the centre one" },
            { "osc?_uni_width",   "stereo spread of the copies" },
            { "osc?_phase_rand",  "0 gives every note the same attack, 1 a free-running feel" },
            { "osc?_filter_bal",  "0 feeds filter 1, 1 feeds filter 2, between feeds both" },
            { "osc?_direct",      "true sends this oscillator past both filters" },
            { "osc?_keytrack",    "false plays the same pitch on every key, for drums, drones and effects" },
            { "osc?_smp_loop",    "Sample type only" },
            { "osc?_grn_size",    "Granular type: length of each grain" },
            { "osc?_grn_density", "Granular type: grains per second" },
            { "osc?_grn_spray",   "random scatter of the grain position: wider, blurrier" },
            { "osc?_grn_speed",   "0 freezes the sound, 1 is original speed, negative runs backwards" },
            { "osc?_grn_shape",   "low is plucked and percussive, high swells like a reversed sound" },
            { "flt?_on",          "a filter that is off passes sound unchanged" },
            { "flt?_drive",       "overdrives the signal going into the filter" },
            { "flt?_morph",       "extra control of the Peak, Morph, Comb, Formant and Phaser types" },
            { "flt?_keytrack",    "1 keeps the tone the same across the keys" },
            { "flt?_mix",         "blend of filtered and unfiltered sound" },
            { "env?_atk_curve",   "bends the attack: negative is fast then slow" },
            { "env?_sustain",     "level held while the key is down" },
            { "lfo?_sync",        "true: lfo?_div sets the speed. false: lfo?_rate does" },
            { "lfo?_mode",        "Trigger restarts on every note, Free runs on regardless, One Shot plays once like an envelope" },
            { "lfo?_fade",        "time to grow to full depth, for vibrato that arrives late" },
            { "lfo?_smooth",      "rounds off corners and steps" } };

        const auto it = hints.find (shownId);
        return it == hints.end() ? nullptr : it->second;
    }

    juce::String paramLine (const ParamInfo& p, const std::string& shownId, const juce::String& otherDefaults)
    {
        juce::String line;
        line << "  " << shownId << (p.isModulatable() ? " ~" : "") << ": " << rangeText (p) << ", default " << valueText (p, p.def) << otherDefaults;
        if (const auto* hint = hintFor (shownId))
            line << ". " << hint;
        return line + "\n";
    }

    // ---- LFO shapes that have names --------------------------------------------------------
    cno::LfoShape namedShape (int index)
    {
        switch (index)
        {
            case 1:  return cno::LfoShape::sine();
            case 2:  return cno::LfoShape::sawUp();
            case 3:  return cno::LfoShape::sawDown();
            case 4:  return cno::LfoShape::square();
            case 5:  return cno::LfoShape::pulseDecay();
            case 6:  return cno::LfoShape::attackSwell();
            default: break;
        }
        return cno::LfoShape::triangle();
    }

    bool sameShape (const cno::LfoShape& a, const cno::LfoShape& b)
    {
        if (a.numPoints != b.numPoints) return false;
        for (int i = 0; i < a.numPoints; ++i)
            if (std::abs (a.x[i] - b.x[i]) > 1.0e-5f || std::abs (a.y[i] - b.y[i]) > 1.0e-5f || std::abs (a.curve[i] - b.curve[i]) > 1.0e-5f)
                return false;
        return true;
    }

    int shapeIndex (const cno::LfoShape& shape)
    {
        for (int i = 0; i < lfoShapeNames().size(); ++i)
            if (sameShape (shape, namedShape (i))) return i;
        return -1;
    }

    juce::var shapeAsVar (const cno::LfoShape& shape)
    {
        juce::Array<juce::var> points;
        for (int p = 0; p < shape.numPoints; ++p)
        {
            juce::Array<juce::var> point;
            point.add (shortest (shape.x[p])); point.add (shortest (shape.y[p])); point.add (shortest (shape.curve[p]));
            points.add (point);
        }
        return points;
    }

    // ---- grammar pieces ----------------------------------------------------------------------
    // A quoted GBNF literal that matches exactly `text`.
    juce::String literal (const juce::String& text)
    {
        juce::String out ("\"");
        for (auto c : text)
        {
            if (c == '\\' || c == '"') out << "\\";
            out << juce::String::charToString (c);
        }
        return out + "\"";
    }

    // The inside of a JSON string for `text` (escapes applied, no surrounding quotes).
    juce::String jsonInside (const juce::String& text)
    {
        const juce::String q = jsonText (text);
        return q.substring (1, q.length() - 1);
    }

    // Many alternatives that share beginnings, as one expression that never has to guess: the
    // names are merged letter by letter, so at each point the next character decides the branch.
    struct Trie
    {
        std::map<juce::juce_wchar, Trie> kids;
        bool leaf = false;
        juce::String tail;                                               // what follows a complete name (never empty)

        void add (const juce::String& text, const juce::String& tailExpr)
        {
            Trie* n = this;
            for (auto c : text) n = &n->kids[c];
            n->leaf = true;
            n->tail = tailExpr;
        }

        juce::String expr() const
        {
            juce::StringArray options;
            if (leaf) options.add (tail);
            for (const auto& [c, kid] : kids)
            {
                juce::String run = juce::String::charToString (c);
                const Trie* n = &kid;
                while (! n->leaf && n->kids.size() == 1)
                {
                    run << juce::String::charToString (n->kids.begin()->first);
                    n = &n->kids.begin()->second;
                }
                options.add (literal (run) + " " + n->expr());
            }
            return options.size() == 1 ? options[0] : "(" + options.joinIntoString (" | ") + ")";
        }
    };

    juce::String alternatives (const juce::StringArray& quotedLiterals)   { return quotedLiterals.joinIntoString (" | "); }

    const char* const kCommonRules =
        "num ::= \"-\"? (\"0\" | [1-9] [0-9]{0,5}) (\".\" [0-9]{1,4})?\n"   // (four decimals: a cent of pitch is 0.0001 of a route; every digit is a token to wait for)
        "int ::= \"-\"? (\"0\" | [1-9] [0-9]{0,2})\n"
        "bool ::= \"true\" | \"false\"\n"
        "str ::= \"\\\"\" char* \"\\\"\"\n"
        "char ::= [^\"\\\\\\x7F\\x00-\\x1F] | \"\\\\\" [\"\\\\/bfnrt]\n"
        "ws ::= \" \"?\n";

    int oscIndex (const juce::String& letter)
    {
        const juce::String l = letter.trim().toUpperCase();
        return l == "A" ? 0 : (l == "B" ? 1 : (l == "C" ? 2 : -1));
    }

    juce::String factoryName (const juce::String& reference)
    {
        return reference.startsWith ("factory:") ? reference.substring (8) : juce::String();
    }
}

// =============================================================================================
const juce::StringArray& soundCategories()
{
    static const juce::StringArray list { "Pad", "Bass", "Lead", "Drums", "Keys", "Pluck", "FX", "Texture",
                                          "Arp", "Bells", "Sequence", "Vocal", "Brass", "Strings", "Chords", "Cinematic" };
    return list;
}

const juce::StringArray& brightnessSteps()
{
    static const juce::StringArray steps { "much darker", "darker", "as it is", "brighter", "much brighter" };
    return steps;
}

const juce::StringArray& lfoShapeNames()
{
    static const juce::StringArray list { "triangle", "sine", "saw up", "saw down", "square", "decay", "swell" };
    return list;
}

// =============================================================================================
namespace
{
    // "distortion (dist), filter (fxf), ...": each effect by name, with its settings' prefix
    juce::String effectOrderText()
    {
        juce::StringArray parts;
        for (int u = 0; u < cno::Fx::Count; ++u)
        {
            const int fx = cno::fxUsualOrder()[u];
            const juce::String prefix = juce::String (cno::paramInfo (cno::fxOnParam (fx)).id).upToLastOccurrenceOf ("_on", false, false);
            const juce::String name = juce::String (cno::fxName (fx)).toLowerCase();
            parts.add (name == prefix ? name : name + " (" + prefix + ")");
        }
        return parts.joinIntoString (", ");
    }

    // "- tremolo (trem): The level rises and falls, ..." for each effect, in the usual order
    juce::String effectLines()
    {
        juce::String t;
        for (int u = 0; u < cno::Fx::Count; ++u)
        {
            const int fx = cno::fxUsualOrder()[u];
            const juce::String prefix = juce::String (cno::paramInfo (cno::fxOnParam (fx)).id).upToLastOccurrenceOf ("_on", false, false);
            t << "- " << juce::String (cno::fxName (fx)).toLowerCase() << " (" << prefix << "): " << cno::fxBlurb (fx) << "\n";
        }
        return t;
    }

    juce::String quotedList (const juce::StringArray& words)
    {
        juce::StringArray quoted;
        for (const auto& w : words) quoted.add (w.quoted());
        return quoted.joinIntoString (", ");
    }
}

juce::String referenceText()
{
    const auto& table = cno::paramTable();
    juce::String t;

    t << "You are the sound designer inside Cnoidal, a software synthesizer. A musician describes a sound in words and "
         "you turn it into synthesizer settings. You cannot hear: reason from what you know about synthesis and from the "
         "measurements you are given.\n\n"

         "HOW CNOIDAL MAKES SOUND\n"
         "- Sources: three oscillators (A, B, C), a sub oscillator and a noise generator. Each oscillator is one of three "
         "types. \"Wavetable\": a set of single-cycle waves; its position moves through the set. \"Sample\": a recording "
         "played at the pitch of the key. \"Granular\": the same recording as a cloud of small grains, for stretched, "
         "frozen and smeared sounds.\n"
         "- Each source feeds filter 1, filter 2 or both. A filter that is switched off passes sound unchanged.\n"
         "- Envelope 1 is the amp envelope: it always shapes the volume of each note. Envelopes 2 to 4 and the four LFOs do "
         "nothing until a modulation route connects them to a setting.\n"
         "- After the voices comes a rack of up to eight effects. Each is off until switched on; switching one on puts it "
         "in the rack. Unless a reply orders them, they run in this order: " + effectOrderText() + ".\n"
         "- The overall level is set for you after you reply, so do not try to make a sound louder or quieter overall.\n\n"

         "THE EFFECTS\n" + effectLines() + "\n"

         "SETTINGS\n"
         "Each line is: id, the values it takes, its default. A ~ after the id means it can be a modulation destination. "
         "Settings that run 0 to 1 are fractions (0.5 is half). Times are in seconds unless marked ms.\n\n";

    // settings that exist once, under their group
    std::string group;
    for (const auto& p : table)
    {
        if (! isOffered (p.id) || familyOf (p.id) != nullptr) continue;
        if (p.group != group)
        {
            group = p.group;
            t << juce::String (group).toUpperCase() << "\n";
        }
        t << paramLine (p, p.id, {});
    }

    // modules that come in identical copies, described once
    for (const auto& family : families())
    {
        t << "\n" << family.title << "\n";
        const std::string& first = family.prefixes.front();
        for (const auto& p : table)
        {
            if (p.id.compare (0, first.size(), first) != 0) continue;
            const std::string suffix = p.id.substr (first.size());

            juce::StringArray others;                                    // copies whose default is different
            for (size_t i = 1; i < family.prefixes.size(); ++i)
            {
                const int other = cno::findParam (family.prefixes[i] + suffix);
                if (other >= 0 && ! juce::exactlyEqual (cno::paramInfo (other).def, p.def))
                    others.add (juce::String (family.prefixes[i]).dropLastCharacters (1) + " " + valueText (cno::paramInfo (other), cno::paramInfo (other).def));
            }
            t << paramLine (p, std::string (family.placeholder) + suffix,
                            others.isEmpty() ? juce::String() : " (" + others.joinIntoString (", ") + ")");
        }
    }

    {
        juce::StringArray names;
        for (int i = 0; i < cno::kNumDivisions; ++i) names.add (jsonText (cno::divisionNames()[i]));
        t << "\nNOTE LENGTHS (D is dotted, T is triplet): " << names.joinIntoString (", ") << "\n";

        names.clear();
        for (const auto& p : table)
            if (isFilterTypeList (p)) { for (const auto& c : p.choices) names.add (jsonText (c)); break; }
        t << "FILTER TYPES: " << names.joinIntoString (", ") << "\n"
             "LP removes what is above the cutoff, HP what is below, BP keeps a band, Notch removes one; 12 is gentle, 24 steep. "
             "Ladder types saturate and thin out as resonance rises, for an analogue character. Morph types move from low-pass "
             "through band-pass to high-pass with flt?_morph. Comb is a very short tuned delay: cutoff sets its pitch, resonance "
             "how long it rings, and with key tracking at 1 it becomes a plucked string. Formant makes vowels; morph moves "
             "through them. Phaser is a set of moving notches.\n";
    }

    t << "\nWARP MODES (wavetable oscillators): Sync and Sync Smooth restart the wave inside each cycle like hard sync. "
         "Bend pushes the wave towards the start or end of the cycle. PWM squeezes it like pulse width. Asym stretches one half. "
         "Mirror plays it forwards then backwards. Flip turns part of it upside down. Quantize reduces it to steps.\n";

    // name lists
    {
        std::map<std::string, juce::StringArray> byCategory;
        std::vector<std::string> order;
        for (int i = 0; i < cno::numFactoryTables(); ++i)
        {
            const auto& info = cno::factoryTableInfo (i);
            if (byCategory.find (info.category) == byCategory.end()) order.emplace_back (info.category);
            byCategory[info.category].add (info.name);
        }
        t << "\nWAVETABLES (for Wavetable oscillators), by kind:\n";
        for (const auto& c : order)
            t << "  " << c << ": " << byCategory[c].joinIntoString (", ") << "\n";

        byCategory.clear();
        order.clear();
        for (int i = 0; i < cno::numFactorySamples(); ++i)
        {
            const auto& info = cno::factorySampleInfo (i);
            if (byCategory.find (info.category) == byCategory.end()) order.emplace_back (info.category);
            byCategory[info.category].add (juce::String (info.name) + (info.loopable ? "" : " (one shot)"));
        }
        t << "\nSAMPLES (for Sample and Granular oscillators), by kind:\n";
        for (const auto& c : order)
            t << "  " << c << ": " << byCategory[c].joinIntoString (", ") << "\n";
    }

    {
        juce::StringArray sources;
        for (int s = cno::ModSrc::None + 1; s < cno::ModSrc::Count; ++s) if (isOfferedSource (s)) sources.add (cno::modSourceId (s));
        // which destinations take their depth in which unit, by the names they are listed under above
        juce::StringArray inUnit[4];
        for (const auto& p : table)
        {
            if (! isOffered (p.id) || ! p.isModulatable()) continue;
            const auto* family = familyOf (p.id);
            const juce::String shown = family == nullptr ? juce::String (p.id)
                                                         : juce::String (family->placeholder) + juce::String (p.id.substr (family->prefixes.front().size()));
            inUnit[(int) depthUnit (p)].addIfNotAlreadyThere (shown);
        }

        t << "\nMODULATION ROUTES\n"
             "A route lets a source move a setting marked ~. Sources: " << sources.joinIntoString (", ") << ".\n"
             "\"amt\" is how far the route moves the setting from where it stands. How it is written depends on the destination:\n"
             "- in octaves, as text: \"amt\": \"2 oct\". Each octave doubles the frequency, so \"2 oct\" takes a cutoff at 400 Hz to "
             "1600. For " << inUnit[(int) Depth::Octaves].joinIntoString (", ") << ".\n"
             "- in semitones, as text: \"amt\": \"0.3 st\", or in octaves, \"-2 oct\". For " << inUnit[(int) Depth::Semitones].joinIntoString (", ") << ".\n"
             "- in cents, as text: \"amt\": \"10 cents\". For " << inUnit[(int) Depth::Cents].joinIntoString (", ") << ".\n"
             "- every other destination: a number from -1 to 1, a fraction of the setting's whole range. For settings that run 0 to 1 "
             "(levels, positions, mixes) it is the change itself.\n"
             "A minus sign turns a route round: \"-2 oct\" closes a filter that \"2 oct\" opens. The routes of the current sound are "
             "shown in the same units.\n"
             "\"bi\": true makes the route swing both ways around the setting, by amt each way: use it for LFO vibrato, pan and position "
             "wobble. Without it the route pushes one way from the setting.\n"
             "\"via\" names a second source that scales the first: lfo1 via modwheel is vibrato brought in with the wheel.\n"
             "LFO shapes: " << lfoShapeNames().joinIntoString (", ") << ". An LFO in \"One Shot\" mode with the decay shape is an extra envelope.\n"
             "MACROS are the knobs the player turns. Give a sound two to four of them: route macro1..macro4 to the "
             "settings each should move, name each one (one or two words, upper case), and say in the notes what each does, "
             "written as M1, M2, M3, M4.\n";
    }

    // What the usual words mean in these settings. The model knows synthesis in general; what it
    // gets wrong without this is which of these settings decides a thing, and by how much.
    t << "\nHOW SOUNDS ARE BUILT\n"
         "What a musician's words usually mean in these settings. Use it to decide the aim and to reach it.\n"
         "How a note starts, holds and ends is envelope 1:\n"
         "- plucked, struck, percussive, short, stab: env1_attack 0.001, env1_sustain 0, env1_decay 0.1 to 0.5 (that is the "
         "length of the note), env1_release no longer than the decay. A bell or a piano is the same with a long decay (1.5 to 6) "
         "and a release to match: it rings out by itself, it does not hold.\n"
         "- such a sound has died away while the key is still down, so env1_release alone changes nothing anyone hears. Asked "
         "for a longer release, a longer tail or more ring, make env1_decay at least twice as long and env1_release with it; asked "
         "for a shorter one, shorten both.\n"
         "- held (organ, lead, strings, brass, pad, drone): env1_sustain 0.7 to 1.\n"
         "- soft, slow, swelling, fading in: env1_attack is the fade-in time: 0.03 to 0.1 soft, 0.3 to 1.5 a pad, more a swell. "
         "Keep env1_atk_curve at 0 unless asked: negative values rise early.\n"
         "- what is heard after the key is let go is env1_release PLUS the delay and the reverb. For short, tight, dry, close: "
         "env1_release under 0.15, reverb_on false, delay_on false. For a long tail, a wash, huge, distant: a long release, and "
         "reverb_on true with reverb_decay 4 or more and reverb_mix 0.3 to 0.5.\n"
         "How bright it is:\n"
         "- the wave: Sine and Triangle are dark and pure, Square hollow, Saw bright and full; FM and Digital tables are glassy or metallic.\n"
         "- a low-pass filter (flt1_on true): a cutoff of 150 to 500 Hz is dark or muffled, 800 to 2500 warm or mellow, 4000 and "
         "up bright. With no filter on, the sound is as bright as its wave. Brighter or darker means moving the cutoff by an "
         "octave or more (double or half), and every route that moves the cutoff counts as well.\n"
         "- a note that starts bright and closes (pluck, bass) is an envelope with sustain 0 routed to flt1_cutoff. One that "
         "opens (brass, a swell, \"opens slowly\") is the same route from an envelope with a slow attack and a high sustain. "
         "The route's amt is in octaves: \"2 oct\" takes 400 Hz to 1600. Two to four octaves is a clear sweep; under one is "
         "hardly heard. Set the cutoff where the sound should be at its darkest and choose the octaves so that its brightest point "
         "is still what was asked for: a warm or dark sound should not open past about 2000 Hz.\n"
         "- flt?_res above 0.5 rings at the cutoff: squelchy, acid, nasal, whistling.\n"
         "Thickness and width: osc?_uni_voices 3 to 7 with osc?_uni_detune 0.1 to 0.3 (fat, wide, lush, supersaw); a second "
         "oscillator an octave down, or the sub, for weight; chorus for a soft ensemble.\n"
         "Movement:\n"
         "- vibrato: an LFO at 5 to 6 Hz to osc?_coarse, amt \"0.2 st\" to \"0.5 st\", bi true; \"0.8 st\" is wide. Tremolo: an "
         "LFO to amp_level. Wobble or wah: an LFO to flt1_cutoff, amt \"1 oct\" to \"3 oct\", bi true.\n"
         "- slow, evolving, drifting: lfo?_sync false and lfo?_rate 0.05 to 0.3, routed to a cutoff, a wavetable position "
         "(osc?_pos) or a pan.\n"
         "- a pitch that drops or zaps (kick, tom, laser): an envelope with sustain 0 routed to osc?_coarse. A decay of 0.03 to "
         "0.08 with amt \"2 oct\" to \"3 oct\" is the thump of a kick; a decay of 0.15 to 0.5 is a laser.\n"
         "- a rimshot, a clap or a snare: a burst of noise through a band-pass (BP 12, 1500 to 4000 Hz, resonance under 0.4) over "
         "a short tonal knock (a sine or triangle at 200 to 500 Hz with a quick pitch drop), all gone within 0.1 to 0.25 s. A "
         "narrower band or a shorter note is too faint to be levelled up to the other drums.\n"
         "Character:\n"
         "- warm, analogue: saw or square through a low-pass near 1000 Hz, a little detune, a little flt?_drive. Cold, glassy, "
         "digital: FM or Digital tables, bright, no drive.\n"
         "- bell, metallic: FM (osc?_xmod_mode \"FM\", osc?_xmod 0.2 to 0.6) or the Bell Tones table, with the struck envelope above.\n"
         "- breathy, airy: noise_on true with noise_level 0.1 to 0.3. A flute is a Sine, a Triangle or the Flute table with a "
         "little noise, env1_attack 0.04 to 0.1 and a vibrato that arrives late (lfo?_fade).\n"
         "- an organ starts at once and holds at full level: env1_attack under 0.01, env1_sustain 1, a short env1_release, no "
         "envelope on the filter. A church or cathedral organ rings on in its reverb.\n"
         "- aggressive, dirty, gritty, screaming: dist_on true with dist_drive 0.7 to 1, and resonance.\n"
         "- a drum or an effect that should not follow the keys: osc?_keytrack false.\n";

    // Sizes for the changes people ask for most, because the listening of 30 December found
    // ASK's changes too small to hear: reverb, release, vibrato, bend and distortion barely moved.
    t << "\nCHANGES THAT ARE HEARD\n"
         "A change the musician asks for has to be heard at once by someone who is not listening for it. Small steps are not: "
         "a tail cut from 5.9 to 3.7 seconds, a brightness that rose by a third and a moderate drive all went unnoticed. So a "
         "change at least doubles or halves what makes it, and \"much\", \"a lot\" or \"lots of\" go further:\n"
         "- more or less reverb, delay or space: double or halve reverb_mix and reverb_decay together (delay_mix and delay_fb for "
         "the delay). \"No reverb\", \"dry\" or \"close\": reverb_on false. Space for a sound that has none: reverb_on true with "
         "reverb_mix 0.3 or more.\n"
         "- a longer or shorter release, tail or fade-out: at least double or halve env1_release, and the reverb or the delay "
         "with it when they make most of the tail.\n"
         "- more or less vibrato, wobble, movement or bend: at least double or halve the depth of the route that makes it, or add "
         "one. A vibrato that is clearly heard is \"0.4 st\" to \"0.8 st\", a wobble \"2 oct\" or more.\n"
         "- more distortion, grit, drive or dirt: dist_on true, dist_drive up by 0.25 or more (0.85 to 1 for \"lots\" or "
         "\"heavy\") and dist_mix 1. If it is already high, choose a harsher dist_type (Wavefold, Rectify, Hard Clip) and add "
         "flt?_drive as well. Less: halve dist_drive, or switch it off.\n"
         "- wider: osc?_uni_voices 4 or more with osc?_uni_width 1, chorus_on true, or hyper_on true with hyper_dimension 0.5 "
         "or more. Narrower or mono: the reverse.\n"
         "- brighter or darker: a cutoff moved by an octave or more, or a brighter or darker wave.\n"
         "- a softer or a harder start: env1_attack at least three times as long, or a third as long.\n";

    // (the words no name may use, from the list the check itself reads: "tine, mallet, ... or ensemble")
    juce::StringArray refused = refusedNameWords();
    const juce::String lastRefused = refused[refused.size() - 1];
    refused.remove (refused.size() - 1);

    t << "\nHOW TO REPLY\n"
         "Reply with one JSON object and nothing else, with these keys in this order:\n"
         "\"aim\": what the finished sound should measure as. Decide it from the request before anything else. It is in the "
         "units of the measurements you are shown: {\"attack_ms\": ..., \"held_db\": ..., \"tail_s\": ..., \"bright\": ...}\n"
         "  attack_ms: how long a held note takes to reach half its loudest level. 0 to 20 starts at once (pluck, bass, organ, "
         "drum, most leads); 40 to 150 is soft; 300 to 1500 a pad; more is a swell.\n"
         "  held_db: its level as the key is let go, against its loudest moment. The key is held for one second, or four for "
         "pads and other sustained kinds. 0 holds (organ, pad, lead, strings, brass); -6 to -15 fades slowly (piano, bell); "
         "-30 has died away under the finger (pluck, drum).\n"
         "  tail_s: how long it rings after the key is let go, echoes and reverb included. Under 0.3 is tight and dry, 0.5 to 2 "
         "natural, 3 and more a wash. Asked for a longer or shorter tail, release or reverb, aim at least twice or at most half "
         "the current figure.\n"
         "  bright: how bright it should be against the current sound, one of " << quotedList (brightnessSteps()) << ". The current "
         "sound's bright_hz is the centre of its spectrum. \"brighter\" and \"darker\" are a clear step (that figure moves by a "
         "fifth, up to threefold); \"much\" is a large one (it at least doubles or halves).\n"
         "  Aim only at what the request speaks of. Everything it does not speak of keeps the current sound's measurement (for a "
         "new sound that is the starting sound's): repeat that figure, and say \"as it is\" unless brighter or darker was asked for "
         "or follows from the request.\n"
         "\"plan\": at most 15 words on how you get from the current sound to the aim, for example \"Slower attack, filter "
         "opens with the envelope, longer reverb.\" The musician reads it, and waits for every word.\n"
         "\"name\", \"category\", \"notes\": always for a new sound. For a change to an existing sound leave all three out, unless "
         "the change is large enough that the name or the notes no longer fit; then give all three.\n"
         "  name: a short name for the sound, two or three words, that says what it sounds like. This is a synth sound: never name "
         "it after a real instrument it imitates (piano, cello, flute, horn, organ, kick and the like) unless an oscillator plays "
         "a factory sample of that instrument (none is a piano: Felt Piano does not sound like one), and never after a maker, "
         "a model or a drum machine (808, Juno, Rhodes). Nor may a name use " << refused.joinIntoString (", ") << " or " << lastRefused
      << ", whatever the sound is made from: each hints at an instrument. A name that promises an instrument disappoints. A "
         "cello-like line can be \"Lone Lament\", a brass-like swell \"Sync Swell\".\n"
         "  category: one of " << soundCategories().joinIntoString (", ") << ". Keys, Strings and Brass only for a sound built "
         "on a factory sample of that instrument (Organ Hall, Analog Strings, Brass Ensemble, a Keys sample other than "
         "Felt Piano). Anything else goes under what it does: a piano-like sound is a Pluck or Chords, a cello-like one a "
         "Lead, a horn-like swell Chords.\n"
         "  notes: one short sentence for the player on what the sound is like, never calling it an instrument it is not, then "
         "what each macro does, for example \"A soft pad that swells. M1 cutoff, M2 space.\"\n"
         "\"set\": only the settings you are changing, as \"id\": value. Everything you leave out stays as it is.\n"
         "\"tables\": optional, the wavetable of an oscillator, for example {\"A\": \"Analog Saw\"}.\n"
         "\"samples\": optional, the sample of a Sample or Granular oscillator, for example {\"B\": \"Choir Aah\"}.\n"
         "\"lfo_shapes\": optional, for example {\"1\": \"sine\"}.\n"
         "\"mod\": optional, routes to add or change, each {\"src\": ..., \"dst\": ..., \"amt\": ...} with optional \"bi\" and \"via\", "
         "amt in the unit MODULATION ROUTES gives its destination. A route with amt 0 removes the route between that source and "
         "destination. Routes you do not mention stay.\n"
         "\"macros\": optional macro names, for example {\"1\": \"CUTOFF\", \"2\": \"SPACE\"}.\n"
         "After you reply, the sound is played and measured. If it misses the aim you are told by how much and asked to put it right.\n"
         "A whole reply to a small change, here \"darker\" asked of a pad whose filter stands at 1800 Hz:\n"
         "{\"aim\": {\"attack_ms\": 400, \"held_db\": 0, \"tail_s\": 2.5, \"bright\": \"darker\"}, \"plan\": \"Lower the cutoff by more than "
         "an octave.\", \"set\": {\"flt1_cutoff\": 700}}\n"
         "It names one setting because one setting changes. The routes, macros and other settings of the sound are not repeated.\n"

         "\nRULES\n"
         "- You are always shown the current sound as its difference from a blank sound, in this same syntax, with its "
         "measurements. Keep what already fits the request and change what does not. Never write a setting, a route or a "
         "macro name that stays as it is: leaving it out keeps it. For a small request such as \"brighter\" or \"less reverb\", "
         "change a few settings and leave out the name, the category and the notes.\n"
         "- A source that is off makes no sound: to use oscillator B set oscB_on to true. A filter does nothing until its "
         "flt?_on is true, and an effect nothing until its _on is true.\n"
         "- Never route modulation to a module that is switched off: when you add a route into one that is off, switch it on in \"set\".\n"
         "- Every macro with a route must have a name, every named macro must have a route into a module that is switched on, "
         "and the notes must mention it. A macro that has nothing left to move is retired by giving it the name \"\" and "
         "leaving it out of the notes.\n"
         "- Use only ids, choices, wavetables, samples and sources that appear above.\n";

    return t;
}

// =============================================================================================
juce::String replyGrammar (bool named)
{
    const auto& table = cno::paramTable();
    juce::String rules;
    std::map<std::string, juce::String> choiceRules;                     // one rule per distinct list of choices

    auto valueRule = [&] (const ParamInfo& p) -> juce::String
    {
        switch (p.type)
        {
            case PType::Bool:  return "bool";
            case PType::Int:   return "int";
            case PType::Float: return "num";
            case PType::Choice: break;
        }
        std::string key;
        for (const auto& c : p.choices) key += c + "\n";
        auto it = choiceRules.find (key);
        if (it == choiceRules.end())
        {
            const juce::String name = "ch" + juce::String ((int) choiceRules.size());
            juce::StringArray names;
            for (const auto& c : p.choices) names.add (literal (jsonText (c)));
            rules << name << " ::= " << alternatives (names) << "\n";
            it = choiceRules.emplace (key, name).first;
        }
        return it->second;
    };

    // a route's depth follows its destination: a fraction, or an interval with its unit
    static const char* const depthRules[] = { "amtnum", "amtoct", "amtst", "amtcents" };
    Trie settings, destinations;
    for (const auto& p : table)
    {
        if (! isOffered (p.id)) continue;
        settings.add (p.id, "\"\\\":\" ws " + valueRule (p));
        if (p.isModulatable())
            destinations.add (p.id, "\"\\\"\" " + juce::String (depthRules[(int) depthUnit (p)]));
    }

    Trie tables, samples;
    for (int i = 0; i < cno::numFactoryTables(); ++i)  tables.add (jsonInside (cno::factoryTableInfo (i).name), "\"\\\"\"");
    for (int i = 0; i < cno::numFactorySamples(); ++i) samples.add (jsonInside (cno::factorySampleInfo (i).name), "\"\\\"\"");

    juce::StringArray categories, sources, shapes;
    for (const auto& c : soundCategories()) categories.add (literal (jsonText (c)));
    for (int s = cno::ModSrc::None + 1; s < cno::ModSrc::Count; ++s) if (isOfferedSource (s)) sources.add (literal (jsonText (cno::modSourceId (s))));
    for (const auto& s : lfoShapeNames()) shapes.add (literal (jsonText (s)));
    juce::StringArray steps;
    for (const auto& s : brightnessSteps()) steps.add (literal (jsonText (s)));

    auto listOf = [] (const juce::String& item) { return "(" + item + " (\",\" ws " + item + ")*)?"; };
    auto key = [] (const char* name) { return literal (jsonText (name) + ":") + " ws "; };

    juce::String g;
    g << "root ::= \"{\" ws " << key ("aim") << "aim \",\" ws " << key ("plan") << "str \",\" ws " << (named ? "titles " : "titles? ")
      << key ("set") << "\"{\" ws " << listOf ("setting") << " ws \"}\" tables? samples? shapes? routes? macros? ws \"}\"\n"
      << "titles ::= " << key ("name") << "str \",\" ws " << key ("category") << "category \",\" ws " << key ("notes") << "str \",\" ws\n"
      << "aim ::= \"{\" ws " << key ("attack_ms") << "whole \",\" ws " << key ("held_db") << "fall \",\" ws " << key ("tail_s") << "secs \",\" ws "
      << key ("bright") << "(" << alternatives (steps) << ") ws \"}\"\n"
      << "whole ::= \"0\" | [1-9] [0-9]{0,4}\n"
      << "fall ::= \"0\" | \"-\" [1-9] [0-9]?\n"
      << "secs ::= (\"0\" | [1-9] [0-9]?) (\".\" [0-9]{1,2})?\n"
      << "tables ::= \",\" ws " << key ("tables") << "\"{\" ws " << listOf ("table") << " ws \"}\"\n"
      << "samples ::= \",\" ws " << key ("samples") << "\"{\" ws " << listOf ("sample") << " ws \"}\"\n"
      << "shapes ::= \",\" ws " << key ("lfo_shapes") << "\"{\" ws " << listOf ("shape") << " ws \"}\"\n"
      << "routes ::= \",\" ws " << key ("mod") << "\"[\" ws " << listOf ("route") << " ws \"]\"\n"
      << "macros ::= \",\" ws " << key ("macros") << "\"{\" ws " << listOf ("macro") << " ws \"}\"\n"
      << "setting ::= \"\\\"\" " << settings.expr() << "\n"
      << "table ::= \"\\\"\" [ABC] \"\\\":\" ws \"\\\"\" " << tables.expr() << "\n"
      << "sample ::= \"\\\"\" [ABC] \"\\\":\" ws \"\\\"\" " << samples.expr() << "\n"
      << "shape ::= \"\\\"\" [1-4] \"\\\":\" ws (" << alternatives (shapes) << ")\n"
      << "route ::= \"{\" ws " << key ("src") << "src \",\" ws " << key ("dst") << "\"\\\"\" dst"
      << " (\",\" ws " << key ("bi") << "bool)? (\",\" ws " << key ("via") << "src)? ws \"}\"\n"
      << "dst ::= " << destinations.expr() << "\n"
      << "amtnum ::= \",\" ws " << key ("amt") << "num\n"
      << "amtoct ::= \",\" ws " << key ("amt") << literal ("\"") << " num " << literal (" oct\"") << "\n"
      << "amtst ::= \",\" ws " << key ("amt") << literal ("\"") << " num " << literal (" ") << " (" << literal ("st") << " | " << literal ("oct") << ") " << literal ("\"") << "\n"
      << "amtcents ::= \",\" ws " << key ("amt") << literal ("\"") << " num " << literal (" cents\"") << "\n"
      << "macro ::= \"\\\"\" [1-4] \"\\\":\" ws str\n"
      << "category ::= " << alternatives (categories) << "\n"
      << "src ::= " << alternatives (sources) << "\n"
      << rules
      << kCommonRules;
    return g;
}

juce::String choiceGrammar (const juce::StringArray& names)
{
    Trie trie;
    for (const auto& n : names) trie.add (jsonInside (n), "\"\\\"\"");
    juce::String g;
    g << "root ::= \"{\" ws \"\\\"start\\\":\" ws \"\\\"\" " << trie.expr() << " ws \"}\"\n"
      << "ws ::= \" \"?\n";
    return g;
}

juce::String parseChoice (const juce::String& reply)
{
    juce::var r;
    if (parseJson (reply, r, kMaxReplyBytes).failed() || ! r.isObject()) return {};
    return r.getProperty ("start", "").toString();
}

// =============================================================================================
juce::var differenceAsReply (const Sound& from, const Sound& to)
{
    const auto& table = cno::paramTable();

    juce::var reply = object();
    set (reply, "name", to.patch.name);
    set (reply, "category", to.patch.category);
    set (reply, "notes", to.patch.notes);

    // A setting counts as different only when it differs by more than saving and loading can
    // move it (a preset's 699.99994 Hz is the default 700 Hz), and numbers are given to six figures.
    juce::var settings = object();
    for (int i = 0; i < cno::kNumParams; ++i)
    {
        const auto& p = table[(size_t) i];
        if (std::abs (p.toNorm (to.values[i]) - p.toNorm (from.values[i])) <= 1.0e-6f) continue;

        juce::var value;
        switch (p.type)
        {
            case PType::Choice: value = juce::String (p.choices[(size_t) juce::jlimit (0, (int) p.choices.size() - 1, juce::roundToInt (to.values[i]))]); break;
            case PType::Bool:   value = to.values[i] > 0.5f; break;
            case PType::Int:    value = juce::roundToInt (to.values[i]); break;
            case PType::Float:  value = sixFigures (to.values[i]); break;
        }
        settings.getDynamicObject()->setProperty (juce::Identifier (p.id), value);
    }
    set (reply, "set", settings);

    juce::var tables = object(), samples = object(), shapes = object(), macros = object();
    for (int o = 0; o < cno::kNumOscs; ++o)
    {
        const juce::String letter = juce::String::charToString ((juce::juce_wchar) ('A' + o));
        if (to.patch.osc[o].table != from.patch.osc[o].table && factoryName (to.patch.osc[o].table).isNotEmpty())
            set (tables, letter, factoryName (to.patch.osc[o].table));
        if (to.patch.osc[o].sample != from.patch.osc[o].sample && factoryName (to.patch.osc[o].sample).isNotEmpty())
            set (samples, letter, factoryName (to.patch.osc[o].sample));
    }
    for (int l = 0; l < cno::kNumLfos; ++l)
        if (! sameShape (to.patch.lfos.shape[l], from.patch.lfos.shape[l]) && shapeIndex (to.patch.lfos.shape[l]) >= 0)
            set (shapes, juce::String (l + 1), lfoShapeNames()[shapeIndex (to.patch.lfos.shape[l])]);
    for (int m = 0; m < cno::kNumMacros; ++m)
        if (to.patch.macroName[m] != from.patch.macroName[m])
            set (macros, juce::String (m + 1), to.patch.macroName[m]);

    juce::Array<juce::var> routes;
    auto routeVar = [&table] (const cno::ModConnection& c, float amount)
    {
        juce::var m = object();
        set (m, "src", cno::modSourceId (c.source));
        set (m, "dst", juce::String (table[(size_t) c.dest].id));
        set (m, "amt", sixFigures (amount));
        if (c.bipolar && amount != 0.0f) set (m, "bi", true);
        if (c.via != cno::ModSrc::None && amount != 0.0f) set (m, "via", cno::modSourceId (c.via));
        return m;
    };
    for (int i = 0; i < to.patch.matrix.count; ++i)
    {
        const auto& c = to.patch.matrix.c[i];
        const int j = from.patch.matrix.find (c.source, c.dest);
        const bool same = j >= 0 && juce::exactlyEqual (from.patch.matrix.c[j].amount, c.amount)
                       && from.patch.matrix.c[j].bipolar == c.bipolar && from.patch.matrix.c[j].via == c.via;
        if (! same) routes.add (routeVar (c, c.amount));
    }
    for (int i = 0; i < from.patch.matrix.count; ++i)
        if (to.patch.matrix.find (from.patch.matrix.c[i].source, from.patch.matrix.c[i].dest) < 0)
            routes.add (routeVar (from.patch.matrix.c[i], 0.0f));

    if (tables.getDynamicObject()->getProperties().size() > 0)  set (reply, "tables", tables);
    if (samples.getDynamicObject()->getProperties().size() > 0) set (reply, "samples", samples);
    if (shapes.getDynamicObject()->getProperties().size() > 0)  set (reply, "lfo_shapes", shapes);
    if (! routes.isEmpty())                                     set (reply, "mod", routes);
    if (macros.getDynamicObject()->getProperties().size() > 0)  set (reply, "macros", macros);
    return reply;
}

bool usesSequencers (const Sound& sound) noexcept
{
    const auto& m = sound.patch.matrix;
    for (int i = 0; i < m.count; ++i)
        for (const int s : { (int) m.c[i].source, (int) m.c[i].via })
            if (s == cno::ModSrc::Seq1 || s == cno::ModSrc::Seq2) return true;
    return false;
}

juce::String describe (const Sound& sound)
{
    juce::String t;
    t << "name: " << sound.patch.name << "\n"
      << "category: " << sound.patch.category << "\n"
      << "notes: " << (sound.patch.notes.isEmpty() ? juce::String ("(none)") : sound.patch.notes) << "\n";

    // which sources are playing, so the wavetable or sample in use is visible even when it is the default one
    juce::StringArray playing;
    for (int o = 0; o < cno::kNumOscs; ++o)
    {
        if (sound.values[cno::oscParam (o, cno::OscP::On)] < 0.5f) continue;
        const int type = juce::roundToInt (sound.values[cno::oscParam (o, cno::OscP::Type)]);
        const juce::String& reference = type == cno::OscType::Wavetable ? sound.patch.osc[o].table : sound.patch.osc[o].sample;
        const juce::String name = factoryName (reference).isNotEmpty() ? factoryName (reference) : reference;
        playing.add ("oscillator " + juce::String::charToString ((juce::juce_wchar) ('A' + o)) + " ("
                     + juce::String (cno::paramInfo (cno::oscParam (o, cno::OscP::Type)).choices[(size_t) juce::jlimit (0, 2, type)])
                     + " \"" + name + "\")");
    }
    if (sound.values[cno::pid::SubOn] > 0.5f)   playing.add ("sub");
    if (sound.values[cno::pid::NoiseOn] > 0.5f) playing.add ("noise");
    t << "sources playing: " << (playing.isEmpty() ? juce::String ("none") : playing.joinIntoString (", ")) << "\n";

    juce::var difference = differenceAsReply (Sound(), sound);
    auto* d = difference.getDynamicObject();
    d->removeProperty ("name");
    d->removeProperty ("category");
    d->removeProperty ("notes");
    if (auto* settings = difference["set"].getDynamicObject())
        for (const auto& p : cno::paramTable())
            if (! isOffered (p.id)) settings->removeProperty (juce::Identifier (p.id));

    // route depths in the units a reply writes them in
    for (int i = 0; i < sound.patch.matrix.count; ++i)
        if (auto* routes = difference["mod"].getArray(); routes != nullptr && i < routes->size())
        {
            const auto& c = sound.patch.matrix.c[i];
            auto* route = routes->getReference (i).getDynamicObject();
            const auto& dest = cno::paramInfo (c.dest);
            if (route != nullptr && route->getProperty ("dst").toString() == juce::String (dest.id) && depthUnit (dest) != Depth::Fraction)
                route->setProperty ("amt", depthText (dest, c.amount));
        }

    t << "difference from a blank sound: " << juce::JSON::toString (difference, true) << "\n";
    return t;
}

// =============================================================================================
juce::String Change::asText() const
{
    const auto& table = cno::paramTable();
    const juce::String letter = juce::String::charToString ((juce::juce_wchar) ('A' + index));
    switch (kind)
    {
        case Kind::Setting:       return juce::String (table[(size_t) param].id) + ": " + before + " -> " + after;
        case Kind::Wavetable:     return "oscillator " + letter + " wavetable: " + after;
        case Kind::Sample:        return "oscillator " + letter + " sample: " + after;
        case Kind::LfoShape:      return "LFO " + juce::String (index + 1) + " shape: " + after;
        case Kind::Route:         return juce::String ("route ") + cno::modSourceId (source) + " -> " + juce::String (table[(size_t) param].id) + ": "
                                       + after + (bipolar ? " both ways" : "")
                                       + (via != cno::ModSrc::None ? juce::String (" via ") + cno::modSourceId (via) : juce::String());
        case Kind::RouteRemoved:  return juce::String ("route ") + cno::modSourceId (source) + " -> " + juce::String (table[(size_t) param].id) + ": removed";
        case Kind::MacroName:     return "macro " + juce::String (index + 1) + " name: " + after;
    }
    return {};
}

std::vector<Change> differences (const Sound& before, const Sound& after)
{
    const auto& table = cno::paramTable();
    std::vector<Change> changes;
    const auto add = [&changes] (Change::Kind kind) -> Change&
    {
        changes.emplace_back();
        changes.back().kind = kind;
        return changes.back();
    };

    // (a value that only went through the preset format and back can differ in its last bit: that is not a change)
    for (int i = 0; i < cno::kNumParams; ++i)
        if (std::abs (table[(size_t) i].toNorm (before.values[i]) - table[(size_t) i].toNorm (after.values[i])) > 1.0e-6f)
        {
            Change& c = add (Change::Kind::Setting);
            c.param = i;
            c.before = juce::String (table[(size_t) i].format (before.values[i]));
            c.after = juce::String (table[(size_t) i].format (after.values[i]));
        }
    for (int o = 0; o < cno::kNumOscs; ++o)
    {
        if (before.patch.osc[o].table != after.patch.osc[o].table)
        {
            Change& c = add (Change::Kind::Wavetable);
            c.index = o;
            c.before = factoryName (before.patch.osc[o].table);
            c.after = factoryName (after.patch.osc[o].table);
        }
        if (before.patch.osc[o].sample != after.patch.osc[o].sample)
        {
            Change& c = add (Change::Kind::Sample);
            c.index = o;
            c.before = factoryName (before.patch.osc[o].sample);
            c.after = factoryName (after.patch.osc[o].sample);
        }
    }
    const auto shapeName = [] (const auto& shape) { return shapeIndex (shape) >= 0 ? lfoShapeNames()[shapeIndex (shape)] : juce::String ("drawn"); };
    for (int l = 0; l < cno::kNumLfos; ++l)
        if (! sameShape (before.patch.lfos.shape[l], after.patch.lfos.shape[l]))
        {
            Change& c = add (Change::Kind::LfoShape);
            c.index = l;
            c.before = shapeName (before.patch.lfos.shape[l]);
            c.after = shapeName (after.patch.lfos.shape[l]);
        }
    // a route's depth in the units the model writes it in: octaves, semitones or cents where the
    // destination is spaced in them, a fraction of the range elsewhere
    const auto depth = [&table] (const cno::ModConnection& route)
    {
        const auto& dest = table[(size_t) route.dest];
        return depthUnit (dest) == Depth::Fraction ? shortNumber (route.amount) : depthText (dest, route.amount);
    };
    for (int i = 0; i < after.patch.matrix.count; ++i)
    {
        const auto& route = after.patch.matrix.c[i];
        const int j = before.patch.matrix.find (route.source, route.dest);

        // (a model that repeats a route it was shown tends to round the depth a little: a depth that
        // still reads the same is not a change)
        const bool sameDepth = j >= 0 && depth (before.patch.matrix.c[j]) == depth (route);
        if (j < 0 || ! sameDepth || before.patch.matrix.c[j].bipolar != route.bipolar || before.patch.matrix.c[j].via != route.via)
        {
            Change& c = add (Change::Kind::Route);
            c.source = route.source;
            c.param = route.dest;
            c.via = route.via;
            c.bipolar = route.bipolar;
            c.before = j >= 0 ? depth (before.patch.matrix.c[j]) : juce::String();
            c.after = depth (route);
        }
    }
    for (int i = 0; i < before.patch.matrix.count; ++i)
        if (after.patch.matrix.find (before.patch.matrix.c[i].source, before.patch.matrix.c[i].dest) < 0)
        {
            Change& c = add (Change::Kind::RouteRemoved);
            c.source = before.patch.matrix.c[i].source;
            c.param = before.patch.matrix.c[i].dest;
            c.before = depth (before.patch.matrix.c[i]);
        }
    for (int m = 0; m < cno::kNumMacros; ++m)
        if (before.patch.macroName[m] != after.patch.macroName[m])
        {
            Change& c = add (Change::Kind::MacroName);
            c.index = m;
            c.before = before.patch.macroName[m];
            c.after = after.patch.macroName[m];
        }
    return changes;
}

bool applyReply (const juce::String& reply, Sound& sound, ApplyReport& report, juce::String& error)
{
    juce::var r;
    if (parseJson (reply, r, kMaxReplyBytes).failed() || ! r.isObject())
    {
        error = "The reply is not a JSON object.";
        return false;
    }

    const auto& table = cno::paramTable();
    const Sound before = sound;
    juce::var data = sound.toVar();
    auto* root = data.getDynamicObject();
    report.plan = r.getProperty ("plan", "").toString().trim();
    if (const auto* aim = r["aim"].getDynamicObject())
    {
        report.aim.given = aim->hasProperty ("attack_ms") && aim->hasProperty ("held_db") && aim->hasProperty ("tail_s") && aim->hasProperty ("bright");
        report.aim.attackMs = juce::jmax (0.0, (double) aim->getProperty ("attack_ms"));
        report.aim.heldDb = juce::jlimit (-99.0, 0.0, (double) aim->getProperty ("held_db"));
        report.aim.tailSeconds = juce::jmax (0.0, (double) aim->getProperty ("tail_s"));
        report.aim.brighter = juce::jmax (0, brightnessSteps().indexOf (aim->getProperty ("bright").toString())) - 2;
        report.aim.given = report.aim.given && brightnessSteps().contains (aim->getProperty ("bright").toString());
    }

    // (a name is one line: a line break, a tab or any other control character in it is a space)
    juce::String name;
    for (const juce::juce_wchar c : r.getProperty ("name", "").toString())
        name << juce::String::charToString (c < 0x20 || c == 0x7f ? (juce::juce_wchar) ' ' : c);
    while (name.contains ("  ")) name = name.replace ("  ", " ");
    name = name.trim();
    const juce::String category = r.getProperty ("category", "").toString().trim();
    const juce::String notes = r.getProperty ("notes", "").toString().trim();
    if (name.isNotEmpty())  root->setProperty ("name", name.substring (0, 40));
    if (notes.isNotEmpty()) root->setProperty ("notes", notes);
    if (category.isNotEmpty())
    {
        if (soundCategories().contains (category) || category == before.patch.category) root->setProperty ("category", category);
        else report.dropped.add ("there is no category called " + category);
    }

    // settings
    if (auto* settings = r["set"].getDynamicObject())
    {
        auto* params = data["params"].getDynamicObject();
        for (const auto& prop : settings->getProperties())
        {
            const juce::String id = prop.name.toString();
            const int index = cno::findParam (id.toStdString());
            if (index < 0 || params == nullptr || id.startsWith ("seq"))
            {
                report.dropped.add ("there is no setting called " + id);
                continue;
            }
            if (! isOffered (id.toStdString()))
            {
                // the level, the player's own setup and the macro knobs: never offered (a reply not
                // held to the grammar, from a server that does not read it, can still name them)
                report.dropped.add (id + " is not the sound's to set");
                continue;
            }
            const auto& info = table[(size_t) index];
            const juce::var& v = prop.value;

            if (info.type == PType::Choice && v.isString())
            {
                bool known = false;
                for (const auto& c : info.choices) known = known || v.toString() == juce::String (c);
                if (! known)
                {
                    report.dropped.add (id + " cannot be " + jsonText (v.toString()));
                    continue;
                }
            }
            else
            {
                // A value the sound's own reader (Patch::fromVar) cannot make a setting of would
                // become that setting's default there, and be listed as a change nobody asked
                // for: null, a list, text that is no number ("bright"), a number past every range
                // (1e999), and true or false for anything but a switch. It stays as it is.
                const bool number = v.isDouble() || v.isInt() || v.isInt64();
                float read = info.def;
                const bool usable = number     ? std::isfinite ((double) v)
                                  : v.isBool() ? info.type == PType::Bool
                                               : v.isString() && info.parse (v.toString().toStdString(), read) && std::isfinite (read);
                if (! usable)
                {
                    report.dropped.add (id + " cannot be " + (number ? juce::String ("a number past every range") : juce::JSON::toString (v, true).substring (0, 40)));
                    continue;
                }
                if (number && (info.type == PType::Float || info.type == PType::Int)
                    && ((double) v < (double) info.min - 1.0e-4 || (double) v > (double) info.max + 1.0e-4))
                    report.dropped.add (id + " = " + shortNumber ((double) v) + " is outside " + shortNumber (info.min) + " to "
                                        + shortNumber (info.max) + "; the nearest value was used");
            }
            params->setProperty (prop.name, v);
        }
    }

    // wavetables and samples
    auto* oscList = data["osc"].getArray();
    auto choose = [&] (const char* replyKey, const char* field, bool isTable)
    {
        auto* chosen = r[replyKey].getDynamicObject();
        if (chosen == nullptr || oscList == nullptr) return;
        for (const auto& prop : chosen->getProperties())
        {
            const int o = oscIndex (prop.name.toString());
            const juce::String wanted = prop.value.toString();
            const bool exists = isTable ? cno::findFactoryTable (wanted.toStdString()) >= 0 : cno::findFactorySample (wanted.toStdString()) >= 0;
            if (o < 0 || o >= oscList->size() || ! exists)
            {
                report.dropped.add (juce::String ("there is no ") + (isTable ? "wavetable" : "sample") + " called " + wanted
                                    + (o < 0 ? " (or no oscillator " + prop.name.toString() + ")" : juce::String()));
                continue;
            }
            if (auto* osc = oscList->getReference (o).getDynamicObject())
                osc->setProperty (field, "factory:" + wanted);
        }
    };
    choose ("tables", "table", true);
    choose ("samples", "sample", false);

    // LFO shapes
    if (auto* shapes = r["lfo_shapes"].getDynamicObject())
        if (auto* lfoList = data["lfo"].getArray())
            for (const auto& prop : shapes->getProperties())
            {
                const int l = prop.name.toString().getIntValue() - 1;
                const int shape = lfoShapeNames().indexOf (prop.value.toString().trim().toLowerCase());
                if (l < 0 || l >= lfoList->size() || shape < 0)
                {
                    report.dropped.add ("LFO " + prop.name.toString() + " cannot have the shape " + prop.value.toString());
                    continue;
                }
                lfoList->set (l, shapeAsVar (namedShape (shape)));
            }

    // modulation routes: add, change, or (amt 0) remove
    if (auto* routes = r["mod"].getArray())
        if (auto* list = data["mod"].getArray())
            for (const auto& m : *routes)
            {
                const juce::String src = m.getProperty ("src", "").toString(), dst = m.getProperty ("dst", "").toString();
                const juce::String via = m.getProperty ("via", "").toString();
                const int dest = cno::findParam (dst.toStdString());
                if (! isOfferedSource (cno::modSourceFromId (src.toStdString())) || dest < 0 || ! table[(size_t) dest].isModulatable()
                    || ! isOffered (table[(size_t) dest].id))
                {
                    report.dropped.add ("a route from " + src + " to " + dst + " is not possible");
                    continue;
                }
                const auto& destInfo = table[(size_t) dest];
                double amount = 0.0;
                juce::String why;
                if (! depthFrom (m.getProperty ("amt", juce::var()), destInfo, amount, why))
                {
                    report.dropped.add (why);
                    continue;
                }

                int existing = -1;
                for (int i = 0; i < list->size(); ++i)
                    if (list->getReference (i).getProperty ("src", "").toString() == src && list->getReference (i).getProperty ("dst", "").toString() == dst)
                        existing = i;

                // a route repeated in the rounded units it was shown in keeps the depth it had (but 0
                // removes it, even one so shallow that it was shown as "0 st")
                if (existing >= 0 && amount != 0.0 && m.getProperty ("amt", {}).isString() && depthUnit (destInfo) != Depth::Fraction)
                {
                    const double had = numberFrom (list->getReference (existing).getProperty ("amt", 0.0), 0.0, -1.0, 1.0);
                    if (depthText (destInfo, had) == depthText (destInfo, amount))
                        amount = had;
                }

                if (amount == 0.0)
                {
                    if (existing >= 0) list->remove (existing);
                    continue;
                }
                if (existing < 0 && list->size() >= cno::kMaxModConnections)
                {
                    report.dropped.add ("there is no room for another route");
                    continue;
                }
                juce::var route = object();
                set (route, "src", src);
                set (route, "dst", dst);
                set (route, "amt", amount);
                if ((bool) m.getProperty ("bi", false)) set (route, "bi", true);
                if (via.isNotEmpty() && isOfferedSource (cno::modSourceFromId (via.toStdString()))) set (route, "via", via);
                else if (via.isNotEmpty()) report.dropped.add ("a route from " + src + " to " + dst + " cannot go via " + via + ": it is there without");
                if (existing >= 0) list->set (existing, route); else list->add (route);
            }

    // macro names
    if (auto* names = r["macros"].getDynamicObject())
        if (auto* list = data["macros"].getArray())
            for (const auto& prop : names->getProperties())
            {
                const int m = prop.name.toString().getIntValue() - 1;
                const juce::String label = prop.value.toString().trim().toUpperCase().substring (0, 24);
                // (macros 5 to 8 are not the model's: it is offered four, as sources and to name)
                if (m < 0 || m >= list->size() || ! isOfferedSource (cno::ModSrc::Macro1 + m))
                {
                    report.dropped.add ("there is no macro " + prop.name.toString());
                    continue;
                }
                list->set (m, label.isEmpty() ? "MACRO " + juce::String (m + 1) : label);       // no name: the macro is not in use
            }

    Sound after;
    if (! Sound::fromVar (data, after, error))
        return false;

    // what actually changed, in the words the window uses
    for (const auto& change : differences (before, after))
        report.changes.add (change.asText());

    sound = after;
    return true;
}

} // namespace cnoidal::assist
