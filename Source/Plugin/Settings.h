// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal - the few settings that belong to the person rather than to a sound or a session:
// the size a new window opens at, the name that goes into the AUTHOR box and the MIDI
// controllers that have been assigned to parameters. Shared by every instance and every host.
#pragma once

#include <juce_core/juce_core.h>

#include <functional>
#include <map>

namespace cnoidal::settings
{

juce::File file();                          // ~/Library/Application Support/Cnoidal/Settings.json on macOS

float windowScale();                        // 1.0 until one has been chosen
void setWindowScale (float scale);

bool nightChart();                          // the dark palette: false until it has been chosen
void setNightChart (bool night);

// "Keep my tuning": loading a preset leaves the tuning as it is. False until it has been chosen.
bool keepTuning();
void setKeepTuning (bool keep);

juce::String author();                      // empty until one has been typed
void setAuthor (const juce::String& name);

// Which MIDI controller moves which parameter: controller number -> parameter id, as taught
// with "Learn MIDI controller". Use Plugin/Controllers.h rather than these directly.
std::map<int, juce::String> controllers();
void setControllers (const std::map<int, juce::String>& map);

// Changes the assignments as the file holds them now, in one step that no other program using
// the same file can come between (another host, the standalone application). False if the file
// could not be written, or its lock could not be had within a few seconds (another program holds
// it, or it cannot be opened): then nothing is written. The other setters do the same.
bool updateControllers (const std::function<void (std::map<int, juce::String>&)>& change);

juce::Time lastChanged();                   // when the file was last written, by anyone

// The user manual and the third-party licence texts are built into the plug-in. These write
// them out next to the settings file, so they can be opened, and return the file; an invalid
// File if that did not work.
juce::File manualPage();
juce::File licencesPage();

} // namespace cnoidal::settings
