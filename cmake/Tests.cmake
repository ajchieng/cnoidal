# Development tools and tests. None of this ships.

# CnoidalTool: renders the editor to PNG, renders presets to WAV, writes and checks the factory bank.
juce_add_console_app(CnoidalTool PRODUCT_NAME "CnoidalTool")
target_sources(CnoidalTool PRIVATE
    Tools/CnoidalTool.cpp
    Tools/FactoryPresets.cpp
    Tools/PresetsSynth.cpp
    Tools/PresetsSpace.cpp
    Tools/PresetsMotion.cpp
    ${CNOIDAL_PLUGIN_SOURCES}
    ${CNOIDAL_UI_SOURCES}
    ${CNOIDAL_ASSIST_SOURCES})
target_include_directories(CnoidalTool PRIVATE Source Tools)
target_compile_definitions(CnoidalTool PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1
    CNOIDAL_ASSIST=1
    CNOIDAL_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    CNOIDAL_VERSION_STRING="${PROJECT_VERSION}"
    CNOIDAL_PRODUCT_NAME="${CNOIDAL_PRODUCT_NAME}"
    CNOIDAL_COMPANY_NAME="${CNOIDAL_COMPANY_NAME}")
target_link_libraries(CnoidalTool
    PRIVATE
        cnoidal_engine
        CnoidalAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Engine tests: plain C++ against the engine library, no JUCE.
add_executable(CnoidalEngineTests Tests/EngineTests.cpp)
target_include_directories(CnoidalEngineTests PRIVATE Source)
target_link_libraries(CnoidalEngineTests PRIVATE cnoidal_engine)

enable_testing()
add_test(NAME engine          COMMAND CnoidalEngineTests)
add_test(NAME presets-level   COMMAND CnoidalTool check)
add_test(NAME presets-state   COMMAND CnoidalTool state)
add_test(NAME presets-repeat  COMMAND CnoidalTool repeat)
set_tests_properties(engine presets-level presets-state presets-repeat PROPERTIES TIMEOUT 900)

# The user's own presets (save, list, step, import, session). Runs in a scratch folder inside the
# build tree instead of the real ~/Music/Cnoidal.
set(CNOIDAL_TEST_USER_DIR "${CMAKE_BINARY_DIR}/test-user-folder")
add_test(NAME presets-user-clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${CNOIDAL_TEST_USER_DIR}")
add_test(NAME presets-user       COMMAND CnoidalTool user)
set_tests_properties(presets-user-clean PROPERTIES FIXTURES_SETUP user_folder)
set_tests_properties(presets-user PROPERTIES
    FIXTURES_REQUIRED user_folder
    ENVIRONMENT "CNOIDAL_USER_DIR=${CNOIDAL_TEST_USER_DIR}"
    TIMEOUT 300)

# Undo and redo, MIDI learn and the wavetable editor's model. Writes settings and a wavetable
# file, so it gets a scratch folder of its own.
set(CNOIDAL_TEST_EDITS_DIR "${CMAKE_BINARY_DIR}/test-edits-folder")
add_test(NAME edits-clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${CNOIDAL_TEST_EDITS_DIR}")
add_test(NAME edits       COMMAND CnoidalTool edits)
set_tests_properties(edits-clean PROPERTIES FIXTURES_SETUP edits_folder)
set_tests_properties(edits PROPERTIES
    FIXTURES_REQUIRED edits_folder
    ENVIRONMENT "CNOIDAL_USER_DIR=${CNOIDAL_TEST_EDITS_DIR}"
    TIMEOUT 300)

# The editor itself: its buttons, its drawing and its keys, worked with a scripted mouse and
# keyboard. It runs on a window that is not there, so nothing appears on screen.
set(CNOIDAL_TEST_UI_DIR "${CMAKE_BINARY_DIR}/test-ui-folder")
add_test(NAME ui-clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${CNOIDAL_TEST_UI_DIR}")
add_test(NAME ui       COMMAND CnoidalTool ui)
set_tests_properties(ui-clean PROPERTIES FIXTURES_SETUP ui_folder)
set_tests_properties(ui PROPERTIES
    FIXTURES_REQUIRED ui_folder
    ENVIRONMENT "CNOIDAL_USER_DIR=${CNOIDAL_TEST_UI_DIR}"
    TIMEOUT 300)

# Text to sound (development prototype): the reply grammar, applying a reply to a sound, the
# checks and the repair loop, all with scripted replies, so no model has to be running.
add_test(NAME assist COMMAND CnoidalTool assist-check)
set_tests_properties(assist PROPERTIES TIMEOUT 300)

# The manual page built into the plug-in has to match docs/MANUAL.md.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(NAME manual-page COMMAND ${Python3_EXECUTABLE} "${CMAKE_SOURCE_DIR}/scripts/make-manual.py" --check)
endif()

# CLAP: load the built plug-in in a minimal host.
if(TARGET Cnoidal_CLAP)
    add_executable(CnoidalClapSmoke Tests/ClapSmokeTest.cpp)
    target_compile_features(CnoidalClapSmoke PRIVATE cxx_std_20)
    target_include_directories(CnoidalClapSmoke PRIVATE clap-juce-extensions/clap-libs/clap/include)
    target_link_libraries(CnoidalClapSmoke PRIVATE ${CMAKE_DL_LIBS})
    add_dependencies(CnoidalClapSmoke Cnoidal_CLAP)
    add_test(NAME clap-smoke COMMAND CnoidalClapSmoke $<TARGET_FILE:Cnoidal_CLAP>)
endif()
