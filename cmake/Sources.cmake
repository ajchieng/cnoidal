# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Source lists. Kept in one place so the plug-in, the tests and the tools agree.
set(CNOIDAL_ENGINE_SOURCES
    Source/Engine/Params.cpp
    Source/Engine/Wavetable.cpp
    Source/Engine/WavetableFactory.cpp
    Source/Engine/TextureFactory.cpp
    Source/Engine/Oscillator.cpp
    Source/Engine/Filter.cpp
    Source/Engine/Effects.cpp
    Source/Engine/MoreEffects.cpp
    Source/Engine/Voice.cpp
    Source/Engine/Engine.cpp
    Source/Engine/Scala.cpp)

set(CNOIDAL_PLUGIN_SOURCES
    Source/Plugin/Controllers.cpp
    Source/Plugin/FactoryBank.cpp
    Source/Plugin/History.cpp
    Source/Plugin/Library.cpp
    Source/Plugin/Patch.cpp
    Source/Plugin/PresetManager.cpp
    Source/Plugin/Settings.cpp
    Source/Plugin/TableDraft.cpp
    Source/Plugin/PluginProcessor.cpp)

set(CNOIDAL_UI_SOURCES
    Source/UI/Theme.cpp
    Source/UI/Widgets.cpp
    Source/UI/Displays.cpp
    Source/UI/SynthPanels.cpp
    Source/UI/Pages.cpp
    Source/UI/Header.cpp
    Source/UI/WavetableEditor.cpp
    Source/UI/AskPage.cpp
    Source/UI/PluginEditor.cpp)

# Text to sound: turns a model's reply into a sound, plays and checks it, and keeps the
# conversation behind the ASK page. Always in CnoidalTool; in the plug-in when CNOIDAL_ASSIST is on.
set(CNOIDAL_ASSIST_SOURCES
    Source/Assist/SoundSpec.cpp
    Source/Assist/SoundCheck.cpp
    Source/Assist/LocalHttp.cpp
    Source/Assist/ModelClient.cpp
    Source/Assist/SoundDesigner.cpp
    Source/Assist/Synonyms.cpp
    Source/Assist/SoundSearch.cpp
    Source/Assist/Audition.cpp
    Source/Assist/ModelServer.cpp
    Source/Assist/Session.cpp)
