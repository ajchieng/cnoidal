# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Development tools and tests. None of this ships.

# CnoidalTool: renders the editor to PNG, renders presets to WAV, writes and checks the factory bank.
# Each factory pack is a file of its own in Tools/Bank (docs/preset-style-guide.md).
file(GLOB CNOIDAL_PRESET_PACKS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Tools/Bank/*.cpp")
juce_add_console_app(CnoidalTool PRODUCT_NAME "CnoidalTool")
target_sources(CnoidalTool PRIVATE
    Tools/CnoidalTool.cpp
    Tools/BankQuality.cpp
    Tools/FactoryPresets.cpp
    Tools/PresetsSynth.cpp
    Tools/PresetsSpace.cpp
    Tools/PresetsMotion.cpp
    ${CNOIDAL_PRESET_PACKS}
    Tests/ProcessorTests.cpp
    Tests/AssistServerTests.cpp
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
    CNOIDAL_DEVELOPMENT=1
    CNOIDAL_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    CNOIDAL_VERSION_STRING="${PROJECT_VERSION}"
    CNOIDAL_PRODUCT_NAME="${CNOIDAL_PRODUCT_NAME}"
    CNOIDAL_COMPANY_NAME="${CNOIDAL_COMPANY_NAME}"
    CNOIDAL_SOURCE_URL="${CNOIDAL_SOURCE_URL}"
    # JUCE's own checks (jassert), which a Release build leaves out: here a failed one writes
    # "JUCE Assertion failure in <file>:<line>", the test goes on, and the tool then ends with
    # status 1, so the test fails (scripts/sanitize.sh counts the lines as well)
    JUCE_LOG_ASSERTIONS=1
    # whether the CLAP format, and so its licences, are in this build (the test in Licences.cmake)
    CNOIDAL_HAS_CLAP=$<TARGET_EXISTS:Cnoidal_CLAP>)
target_link_libraries(CnoidalTool
    PRIVATE
        cnoidal_engine
        CnoidalAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Engine tests: plain C++ against the engine library, no JUCE. The second program plays random
# patches much harder and holds one case for each fault that has been found and fixed.
add_executable(CnoidalEngineTests Tests/EngineTests.cpp)
target_include_directories(CnoidalEngineTests PRIVATE Source)
target_link_libraries(CnoidalEngineTests PRIVATE cnoidal_engine)

add_executable(CnoidalEngineStress Tests/EngineStress.cpp)
target_include_directories(CnoidalEngineStress PRIVATE Source)
target_link_libraries(CnoidalEngineStress PRIVATE cnoidal_engine)

enable_testing()

# CNOIDAL_TEST_AS_INTEL runs every test program below as Intel code, through Rosetta: the whole
# suite on the Intel half of a universal build made on an Apple-silicon Mac. CI does this once.
option(CNOIDAL_TEST_AS_INTEL "Run the tests as Intel code through Rosetta (universal build, Apple silicon)" OFF)
set(CNOIDAL_RUN "")
if(CNOIDAL_TEST_AS_INTEL)
    if(NOT APPLE OR NOT CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "arm64" OR NOT CNOIDAL_UNIVERSAL OR CNOIDAL_SANITIZE)
        message(FATAL_ERROR "CNOIDAL_TEST_AS_INTEL needs a universal build (-DCNOIDAL_UNIVERSAL=ON) "
                            "without a sanitizer, on an Apple-silicon Mac")
    endif()
    execute_process(COMMAND arch -x86_64 /usr/bin/true RESULT_VARIABLE CNOIDAL_NO_ROSETTA OUTPUT_QUIET ERROR_QUIET)
    if(CNOIDAL_NO_ROSETTA)
        message(FATAL_ERROR "CNOIDAL_TEST_AS_INTEL needs Rosetta: softwareupdate --install-rosetta --agree-to-license")
    endif()
    set(CNOIDAL_RUN arch -x86_64)
    # Proof that the run is Intel code: a process Rosetta translates reads 1 here.
    add_test(NAME as-intel COMMAND ${CNOIDAL_RUN} /usr/sbin/sysctl -n sysctl.proc_translated)
    set_tests_properties(as-intel PROPERTIES PASS_REGULAR_EXPRESSION "^1")
endif()

add_test(NAME engine          COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalEngineTests>)
add_test(NAME engine-stress   COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalEngineStress>)
set_tests_properties(engine-stress PROPERTIES TIMEOUT 900)

# The same two programs as Intel code, on an Apple-silicon Mac, through Rosetta. Some faults only
# show there: a number that is not a number converts to 0 on Apple silicon and to the most
# negative integer on Intel. (Not in a sanitizer build: the sanitizers do not run under Rosetta.)
if(APPLE AND CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "arm64" AND NOT CNOIDAL_SANITIZE AND NOT CNOIDAL_TEST_AS_INTEL)
    execute_process(COMMAND arch -x86_64 /usr/bin/true RESULT_VARIABLE CNOIDAL_NO_ROSETTA OUTPUT_QUIET ERROR_QUIET)
    if(CNOIDAL_NO_ROSETTA)
        message(STATUS "Rosetta is not installed: the Intel runs of the engine tests are skipped")
        add_test(NAME engine-intel        COMMAND ${CMAKE_COMMAND} -E echo "SKIP: Rosetta is not installed")
        add_test(NAME engine-stress-intel COMMAND ${CMAKE_COMMAND} -E echo "SKIP: Rosetta is not installed")
        set_tests_properties(engine-intel engine-stress-intel PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP")
    elseif(CNOIDAL_UNIVERSAL)
        add_test(NAME engine-intel        COMMAND arch -x86_64 $<TARGET_FILE:CnoidalEngineTests> --quick)
        add_test(NAME engine-stress-intel COMMAND arch -x86_64 $<TARGET_FILE:CnoidalEngineStress>)
        set_tests_properties(engine-intel engine-stress-intel PROPERTIES TIMEOUT 1800)
    else()
        cnoidal_add_engine(cnoidal_engine_intel)
        add_executable(CnoidalEngineTestsIntel Tests/EngineTests.cpp)
        add_executable(CnoidalEngineStressIntel Tests/EngineStress.cpp)
        foreach(target cnoidal_engine_intel CnoidalEngineTestsIntel CnoidalEngineStressIntel)
            set_target_properties(${target} PROPERTIES OSX_ARCHITECTURES x86_64)
        endforeach()
        foreach(target CnoidalEngineTestsIntel CnoidalEngineStressIntel)
            target_include_directories(${target} PRIVATE Source)
            target_link_libraries(${target} PRIVATE cnoidal_engine_intel)
        endforeach()
        add_test(NAME engine-intel        COMMAND CnoidalEngineTestsIntel --quick)
        add_test(NAME engine-stress-intel COMMAND CnoidalEngineStressIntel)
        set_tests_properties(engine-intel engine-stress-intel PROPERTIES TIMEOUT 1800)
    endif()
endif()
# CnoidalTool gives itself an empty scratch user folder unless CNOIDAL_USER_DIR names one, so
# these read the factory bank alone and never the real ~/Music/Cnoidal.
#
# The bank's level and repeat checks run in parts (every n-th sound), so that `ctest -j` plays
# them side by side; scripts/validate.sh --full-bank runs each whole.
set(CNOIDAL_BANK_TESTS presets-state)
foreach(k 1 2 3 4)
    add_test(NAME presets-level-${k} COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> check --shard ${k}/4)
    list(APPEND CNOIDAL_BANK_TESTS presets-level-${k})
endforeach()
foreach(k 1 2)
    add_test(NAME presets-repeat-${k} COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> repeat --shard ${k}/2)
    list(APPEND CNOIDAL_BANK_TESTS presets-repeat-${k})
endforeach()
add_test(NAME presets-state   COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> state)
# The bank built into the plug-in is the one that Tools/Presets*.cpp describe, the review files in
# Assets/Presets hold the same, docs/preset-tags.md lists the tags, and the factory rules work.
add_test(NAME presets-code COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> bank)
set_tests_properties(presets-code PROPERTIES TIMEOUT 300)
# Every factory preset still sounds as it did when Tests/reference/presets.json was recorded.
add_test(NAME presets-reference COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> fingerprint)
# No part of the engine loses the last sound that used it, no expression share falls below its
# aim, and the gaps listed in Tests/reference/coverage-gaps.txt (a sample and the tags that no
# factory sound uses yet) are still gaps.
add_test(NAME presets-coverage COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> coverage
                                       --allowed "${CMAKE_SOURCE_DIR}/Tests/reference/coverage-gaps.txt")
# No two factory sounds are near-copies, by ear or by their settings. What it heard is kept in the
# build folder, so a run after a change hears only the sounds that changed.
add_test(NAME presets-similar COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> similar
                                      --cache "${CMAKE_BINARY_DIR}/similar-cache.json")
# The checks for sounds made after docs/presets-500-plan.md (Tools/BankQuality.h): each catches a
# sound built to miss it and passes one built to meet it, every category has the limits of the
# plan's table and is held to the checks BankQuality.h says, and every sound the plan's list says
# predates it is still in the bank, with no sound added to that list since. `check` holds the new
# sounds to them; `similar` to the novelty gate.
add_test(NAME presets-quality  COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> quality-check)
add_test(NAME presets-pre-plan COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> pre-plan)
list(APPEND CNOIDAL_BANK_TESTS presets-reference presets-coverage presets-similar presets-quality presets-pre-plan)
# Every factory sample made after the plan keeps 4 dB from every other factory sample, and every
# table made after it 4 dB from every other table, by the bands `similar` hears sounds by
# (docs/design-new-material.md); the older ones are listed in Tests/reference/pre-plan-material.txt.
add_test(NAME material-apart COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> material)
set_tests_properties(engine ${CNOIDAL_BANK_TESTS} PROPERTIES TIMEOUT 900)

# The user's own presets (save, list, step, import, session). Runs in a scratch folder inside the
# build tree instead of the real ~/Music/Cnoidal.
set(CNOIDAL_TEST_USER_DIR "${CMAKE_BINARY_DIR}/test-user-folder")
add_test(NAME presets-user-clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${CNOIDAL_TEST_USER_DIR}")
add_test(NAME presets-user       COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> user)
set_tests_properties(presets-user-clean PROPERTIES FIXTURES_SETUP user_folder)
set_tests_properties(presets-user PROPERTIES
    FIXTURES_REQUIRED user_folder
    ENVIRONMENT "CNOIDAL_USER_DIR=${CNOIDAL_TEST_USER_DIR}"
    TIMEOUT 300)

# Undo and redo, MIDI learn and the wavetable editor's model. Writes settings and a wavetable
# file, so it gets a scratch folder of its own.
set(CNOIDAL_TEST_EDITS_DIR "${CMAKE_BINARY_DIR}/test-edits-folder")
add_test(NAME edits-clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${CNOIDAL_TEST_EDITS_DIR}")
add_test(NAME edits       COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> edits)
set_tests_properties(edits-clean PROPERTIES FIXTURES_SETUP edits_folder)
set_tests_properties(edits PROPERTIES
    FIXTURES_REQUIRED edits_folder
    ENVIRONMENT "CNOIDAL_USER_DIR=${CNOIDAL_TEST_EDITS_DIR}"
    TIMEOUT 300)

# The editor itself: its buttons, its drawing and its keys, worked with a scripted mouse and
# keyboard. It runs on a window that is not there, so nothing appears on screen.
set(CNOIDAL_TEST_UI_DIR "${CMAKE_BINARY_DIR}/test-ui-folder")
add_test(NAME ui-clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${CNOIDAL_TEST_UI_DIR}")
add_test(NAME ui       COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> ui)
set_tests_properties(ui-clean PROPERTIES FIXTURES_SETUP ui_folder)
set_tests_properties(ui PROPERTIES
    FIXTURES_REQUIRED ui_folder
    ENVIRONMENT "CNOIDAL_USER_DIR=${CNOIDAL_TEST_UI_DIR}"
    TIMEOUT 300)

# What the plug-in does with input it did not write: damaged saved states and presets, audio files
# whose headers lie, a host clock that is not a number (Tests/ProcessorTests.cpp).
add_test(NAME processor COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> processor)
set_tests_properties(processor PROPERTIES TIMEOUT 600)

# Text to sound (development prototype): the reply grammar, applying a reply to a sound, the
# checks and the repair loop, all with scripted replies, so no model has to be running.
add_test(NAME assist COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> assist-check)
# (about 80 s on a quiet M5 Pro; its answers are made on a low-priority thread, which a busy Mac
# runs several times slower: 328 s by itself on a busy one, and past 600 s beside the other tests
# at a load of over 100. Its own waits follow the work, so this limit is for a run that hangs.)
set_tests_properties(assist PROPERTIES TIMEOUT 1800)

# Talking to the model's server, against a scripted server on this computer that answers at
# endless length, redirects, trickles, goes quiet or is not there (Tests/AssistServerTests.cpp).
add_test(NAME assist-server COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> assist-server)
set_tests_properties(assist-server PROPERTIES TIMEOUT 300)

# No test runs in a user folder that holds anything, nor in the real one (Tests/user-folder-guard.cmake).
add_test(NAME user-folder-guard COMMAND ${CMAKE_COMMAND} -DTOOL=$<TARGET_FILE:CnoidalTool> -DFOLDER=${CMAKE_BINARY_DIR}/test-guard-folder
                                        -P "${CMAKE_SOURCE_DIR}/Tests/user-folder-guard.cmake")
set_tests_properties(user-folder-guard PROPERTIES TIMEOUT 600)

# The ASK bench, without a model: its request files name real sounds and expectations the scorer
# understands, a round trip leaves out the sound its request came from, every request carries the
# seed, and a sound played again ranks itself first among the bank.
add_test(NAME ask-bench COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> ask-bench check)
set_tests_properties(ask-bench PROPERTIES TIMEOUT 600)

# CnoidalTool's own workings, where the tests above rest on them: a failed JUCE check ends a run
# with status 1, a wait for work on another thread follows the work, `fingerprint --write` says
# what it changes in Tests/reference/presets.json, and `presets` clears what a stopped run left.
add_test(NAME tool COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalTool> tool-check)
set_tests_properties(tool PROPERTIES TIMEOUT 300)

# The manual page built into the plug-in has to match docs/MANUAL.md.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(NAME manual-page COMMAND ${Python3_EXECUTABLE} "${CMAKE_SOURCE_DIR}/scripts/make-manual.py" --check)
else()
    add_test(NAME manual-page COMMAND ${CMAKE_COMMAND} -E echo "SKIP: Python 3 was not found, so the manual page is not compared")
    set_tests_properties(manual-page PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP")
endif()

# scripts/build.sh and scripts/sanitize.sh configure the tests in, and fail when ctest finds none to
# run (a folder configured without them, a name that matches none), with a stand-in for cmake
# (Tests/runner-test.sh).
if(NOT WIN32)
    add_test(NAME runner-scripts COMMAND bash "${CMAKE_SOURCE_DIR}/Tests/runner-test.sh" "${CMAKE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/test-runners")
    set_tests_properties(runner-scripts PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()

# macOS: every bundle the build made passes `codesign --verify --strict`, as built and as a copy out
# of a tar file (Tests/signature-test.sh). Only the VST3 used to (audit of 2 January 2027, 13).
if(APPLE)
    set(CNOIDAL_SIGNED_BUNDLES "")
    foreach(format_target Cnoidal_AU Cnoidal_VST3 Cnoidal_CLAP Cnoidal_Standalone)
        if(TARGET ${format_target})
            list(APPEND CNOIDAL_SIGNED_BUNDLES "$<TARGET_BUNDLE_DIR:${format_target}>")
        endif()
    endforeach()
    add_test(NAME bundle-signatures COMMAND bash "${CMAKE_SOURCE_DIR}/Tests/signature-test.sh" "${CMAKE_BINARY_DIR}/test-signatures"
                                            ${CNOIDAL_SIGNED_BUNDLES})
endif()

# macOS: scripts/install-local.sh with a home folder of its own (nothing real is touched): a build
# installs and passes the strict check, and a copy, signature, check or rename that fails leaves
# what was installed as it was, with status 1 (Tests/install-test.sh).
if(APPLE)
    add_test(NAME install-local COMMAND bash "${CMAKE_SOURCE_DIR}/Tests/install-test.sh" "${CMAKE_SOURCE_DIR}/scripts/install-local.sh"
                                        "${CMAKE_BINARY_DIR}" "${CMAKE_BINARY_DIR}/test-install")
    set_tests_properties(install-local PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()

# The uninstaller, on a folder that stands in for / (nothing real is touched).
if(APPLE)
    add_test(NAME uninstaller COMMAND bash "${CMAKE_SOURCE_DIR}/Tests/uninstall-test.sh" "${CMAKE_SOURCE_DIR}/scripts/uninstall-macos.sh"
                                      "${CMAKE_BINARY_DIR}" "${CMAKE_BINARY_DIR}/test-uninstall")
endif()

# CLAP: load the built plug-in in a minimal host.
if(TARGET Cnoidal_CLAP)
    add_executable(CnoidalClapSmoke Tests/ClapSmokeTest.cpp)
    target_compile_features(CnoidalClapSmoke PRIVATE cxx_std_20)
    target_include_directories(CnoidalClapSmoke PRIVATE clap-juce-extensions/clap-libs/clap/include)
    target_link_libraries(CnoidalClapSmoke PRIVATE ${CMAKE_DL_LIBS})
    add_dependencies(CnoidalClapSmoke Cnoidal_CLAP)
    # The host loads the plug-in itself, which makes no scratch folder as CnoidalTool does: without
    # one given here it would read the real ~/Music/Cnoidal and the real settings, and what it
    # finds there could decide the test.
    set(CNOIDAL_TEST_CLAP_DIR "${CMAKE_BINARY_DIR}/test-clap-folder")
    add_test(NAME clap-smoke-clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${CNOIDAL_TEST_CLAP_DIR}")
    add_test(NAME clap-smoke COMMAND ${CNOIDAL_RUN} $<TARGET_FILE:CnoidalClapSmoke> $<TARGET_FILE:Cnoidal_CLAP>)
    set_tests_properties(clap-smoke-clean PROPERTIES FIXTURES_SETUP clap_folder)
    set_tests_properties(clap-smoke PROPERTIES
        FIXTURES_REQUIRED clap_folder
        ENVIRONMENT "CNOIDAL_USER_DIR=${CNOIDAL_TEST_CLAP_DIR}")
endif()

# Under a sanitizer everything runs several times slower (the thread sanitizer about ten times),
# and a slow test must not be taken for one that hangs: the time limits above are for the plain
# build.
if(CNOIDAL_SANITIZE)
    set_tests_properties(engine engine-stress ${CNOIDAL_BANK_TESTS}
                         presets-user edits ui processor assist assist-server ask-bench PROPERTIES TIMEOUT 3600)
endif()

# How much longer than on the plain build a test may take for what it times (Tests/TestTime.h):
# the thread sanitizer runs about ten times slower, the address sanitizer and Intel code through
# Rosetta about three. -DCNOIDAL_TEST_TIME_SCALE=<n> sets it for a slow machine.
set(CNOIDAL_TEST_TIME_SCALE "" CACHE STRING "Multiplies the tests' time limits (empty: from the kind of build)")
if(CNOIDAL_TEST_TIME_SCALE)
    set(CNOIDAL_TIME_SCALE ${CNOIDAL_TEST_TIME_SCALE})
elseif(CNOIDAL_SANITIZE STREQUAL "thread")
    set(CNOIDAL_TIME_SCALE 10)
elseif(CNOIDAL_SANITIZE STREQUAL "address" OR CNOIDAL_TEST_AS_INTEL)
    set(CNOIDAL_TIME_SCALE 3)
else()
    set(CNOIDAL_TIME_SCALE 1)
endif()
get_property(CNOIDAL_ALL_TESTS DIRECTORY PROPERTY TESTS)
if(CNOIDAL_ALL_TESTS)
    set_property(TEST ${CNOIDAL_ALL_TESTS} APPEND PROPERTY ENVIRONMENT "CNOIDAL_TEST_TIME_SCALE=${CNOIDAL_TIME_SCALE}")
endif()
# A scale asked for (a slow or busy machine) lengthens the limit ctest keeps on each whole test as
# well (rounded up to a whole number; a test with no limit of its own has ctest's 1500 s).
if(CNOIDAL_TEST_TIME_SCALE AND CNOIDAL_ALL_TESTS)
    string(REGEX MATCH "^[0-9]+" whole "${CNOIDAL_TEST_TIME_SCALE}")
    if(NOT whole)
        set(whole 1)
    endif()
    if(NOT CNOIDAL_TEST_TIME_SCALE MATCHES "^[0-9]+$")
        math(EXPR whole "${whole} + 1")
    endif()
    foreach(test IN LISTS CNOIDAL_ALL_TESTS)
        get_test_property(${test} TIMEOUT limit)
        if(NOT limit)
            set(limit 1500)
        endif()
        math(EXPR limit "${limit} * ${whole}")
        set_tests_properties(${test} PROPERTIES TIMEOUT ${limit})
    endforeach()
endif()
# A CNOIDAL_USER_DIR, CNOIDAL_AI_RUN_DIR or CNOIDAL_AI_PORT exported in the shell (by someone who
# keeps their library on another disk, say) never reaches a test: the tests given a folder above
# keep it, and in the others CnoidalTool makes a scratch folder of its own (clap-smoke, which loads
# the plug-in without CnoidalTool, is one of those given a folder).
foreach(test IN LISTS CNOIDAL_ALL_TESTS)
    get_test_property(${test} ENVIRONMENT environment)
    set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT_MODIFICATION "CNOIDAL_AI_RUN_DIR=unset:" "CNOIDAL_AI_PORT=unset:")
    if(NOT environment MATCHES "CNOIDAL_USER_DIR=")
        set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT_MODIFICATION "CNOIDAL_USER_DIR=unset:")
    endif()
endforeach()
# the engine's own Intel run, through Rosetta in any build
if(TEST engine-stress-intel AND CNOIDAL_TIME_SCALE LESS 3)
    set_property(TEST engine-intel engine-stress-intel APPEND PROPERTY ENVIRONMENT "CNOIDAL_TEST_TIME_SCALE=3")
endif()
