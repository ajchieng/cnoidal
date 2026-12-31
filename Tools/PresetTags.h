// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// The words the factory bank is tagged with, and the names it must not use. docs/preset-tags.md
// lists the same words for people; `CnoidalTool bank` fails when the two disagree.
#pragma once

#include <juce_core/juce_core.h>

#include "Plugin/NameRules.h"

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
                          "pop", "experimental", "electro", "downtempo", "chiptune", "r&b", "trap", "drill",
                          // the eight families of docs/presets-500-plan.md (decision 4)
                          "dub", "industrial", "garage", "breakbeat", "disco", "latin", "afro", "game" } },
        { "character",  { "warm", "bright", "dark", "wide", "gritty", "clean", "evolving", "plucky", "airy", "metallic",
                          "soft", "punchy", "glassy", "hollow", "lush", "deep", "thin", "dirty", "detuned", "analog",
                          "digital", "vintage", "organic", "noisy", "glitchy", "smooth", "aggressive", "dreamy", "eerie",
                          "percussive", "rhythmic", "sub", "short", "long", "dry", "microtonal" } },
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
// imitates. The list lives with the plug-in's code (Plugin/NameRules.h), because ASK holds the
// sounds it writes to it as well.
using cnoidal::deniedWords;
using cnoidal::deniedWordIn;

} // namespace cnoidal::bank
