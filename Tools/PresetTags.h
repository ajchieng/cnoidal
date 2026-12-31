// The words the factory bank is tagged with, and the names it must not use. docs/preset-tags.md
// lists the same words for people; `CnoidalTool bank` fails when the two disagree.
#pragma once

#include <juce_core/juce_core.h>

namespace cnoidal::bank
{

struct TagGroup
{
    const char* name;
    juce::StringArray tags;
};

inline const std::vector<TagGroup>& tagGroups()
{
    static const std::vector<TagGroup> groups {
        { "genre",      { "techno", "house", "trance", "dnb", "dubstep", "hip-hop", "lo-fi", "synthwave", "ambient", "cinematic",
                          "pop", "experimental", "electro", "downtempo", "chiptune", "r&b", "trap", "drill" } },
        { "character",  { "warm", "bright", "dark", "wide", "gritty", "clean", "evolving", "plucky", "airy", "metallic",
                          "soft", "punchy", "glassy", "hollow", "lush", "deep", "thin", "dirty", "detuned", "analog",
                          "digital", "vintage", "organic", "noisy", "glitchy", "smooth", "aggressive", "dreamy", "eerie",
                          "percussive", "rhythmic", "sub", "short", "long", "dry" } },
        // a sound tagged with one of these has to do it: see `claims` in Tools/FactoryPresets.cpp
        { "expression", { "velocity", "mod-wheel", "aftertouch", "mpe" } },
        { "engine",     { "wavetable", "sample", "granular", "fm", "warp", "parallel-filter", "sequencer", "arp", "unison",
                          "cnoidal", "glide", "mono" } },
    };
    return groups;
}

inline bool isKnownTag (const juce::String& tag)
{
    for (const auto& g : tagGroups())
        if (g.tags.contains (tag)) return true;
    return false;
}

// Makers, instruments, models, artists: a factory sound is named for what it is, not for what it
// imitates. Matched as whole words, ignoring case, in names and notes.
inline const juce::StringArray& deniedWords()
{
    static const juce::StringArray words {
        "juno", "moog", "minimoog", "303", "tb-303", "808", "909", "707", "606", "dx7", "dx-7", "jupiter", "prophet",
        "oberheim", "ob-x", "obxa", "solina", "clavinet", "hoover", "rhodes", "wurlitzer", "wurli", "mellotron", "hammond",
        "leslie", "korg", "roland", "yamaha", "nord", "serum", "sylenth", "omnisphere", "kontakt", "cs-80", "cs80",
        "polysix", "ms-20", "ms20", "sh-101", "sh101", "d-50", "d50", "vangelis", "kraftwerk", "deadmau5", "skrillex",
        "stradivarius", "steinway", "fender", "gibson", "marshall", "lexicon", "eventide",
    };
    return words;
}

// The denied word that `text` contains, or empty. "TB-303" and "808-style" both count.
inline juce::String deniedWordIn (const juce::String& text)
{
    for (const char* breaks : { " \t\n,.;:!?()[]\"'/", " \t\n,.;:!?()[]\"'/-" })
    {
        juce::StringArray words;
        words.addTokens (text.toLowerCase(), breaks, {});
        for (const auto& w : words)
            if (deniedWords().contains (w)) return w;
    }
    return {};
}

} // namespace cnoidal::bank
