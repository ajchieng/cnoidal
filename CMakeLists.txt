# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

cmake_minimum_required(VERSION 3.22)

# ---------------------------------------------------------------------------------------------
# Cnoidal - hybrid wavetable / sample / granular synthesizer
#
#   AU (Logic, GarageBand, MainStage) . VST3 (Ableton Live, FL Studio, Cubase, Studio One,
#   Reaper, Bitwig ...) . CLAP (Bitwig, Reaper, Studio One, FL Studio) . Standalone
#
# Everything that identifies the product lives in the block below. Once you have shipped a
# release, never change the two four-character codes or the bundle id: hosts key saved
# sessions and automation on them.
# ---------------------------------------------------------------------------------------------
set(CNOIDAL_PRODUCT_NAME      "Cnoidal"             CACHE STRING "Name shown in hosts and in the UI")
set(CNOIDAL_COMPANY_NAME      "Chieng"              CACHE STRING "Manufacturer name shown in hosts")
set(CNOIDAL_BUNDLE_ID         "com.chieng.cnoidal"  CACHE STRING "Bundle identifier / CLAP id")
set(CNOIDAL_MANUFACTURER_CODE "Chng"                CACHE STRING "4 characters, at least one upper case")
set(CNOIDAL_PLUGIN_CODE       "Cnoi"                CACHE STRING "4 characters, at least one upper case")
set(CNOIDAL_COPYRIGHT_HOLDER  "Alexander Jin Sing Chieng" CACHE STRING "Who holds the copyright: a person's or a company's full legal name. The manufacturer name above is the brand and need not be the same")
# The copyright line written into the bundles and the Licences page. Not cached, so it follows
# the holder also in a build folder that was configured before the holder was named.
set(CNOIDAL_COPYRIGHT         "Copyright (c) 2026 ${CNOIDAL_COPYRIGHT_HOLDER}")
set(CNOIDAL_SOURCE_URL        "https://github.com/ajchieng/cnoidal" CACHE STRING "Where the source is published (named in the built-in licence notice, as the AGPL asks)")

option(CNOIDAL_UNIVERSAL   "Build a universal (arm64 + x86_64) binary on macOS"             OFF)
option(CNOIDAL_BUILD_CLAP  "Also build the CLAP format (needs ./clap-juce-extensions)"      ON)
option(CNOIDAL_BUILD_TESTS "Build the engine tests, the offline renderer and the UI snapshot tool" ON)
option(CNOIDAL_COPY_AFTER_BUILD "Install the plug-ins into the user's plug-in folders after each build" OFF)
option(CNOIDAL_ASSIST      "Build text to sound (the ASK page) into the plug-in"            ON)

# These two must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
if(CNOIDAL_UNIVERSAL)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

project(Cnoidal VERSION 1.2.0 LANGUAGES C CXX)

# The product's identity, written into the build folder for the scripts (package, validate,
# install, uninstall), so that the names and codes they use are always the ones this build used.
set(CNOIDAL_IDENTITY "# Written by CMake from CMakeLists.txt: what this build folder makes. Read by the scripts in scripts/.\n")
foreach(key PRODUCT_NAME COMPANY_NAME BUNDLE_ID MANUFACTURER_CODE PLUGIN_CODE SOURCE_URL)
    string(REPLACE "'" "'\\''" value "${CNOIDAL_${key}}")
    string(APPEND CNOIDAL_IDENTITY "CNOIDAL_${key}='${value}'\n")
endforeach()
string(APPEND CNOIDAL_IDENTITY "CNOIDAL_VERSION='${PROJECT_VERSION}'\n")
string(APPEND CNOIDAL_IDENTITY "CNOIDAL_MACOS_MIN='${CMAKE_OSX_DEPLOYMENT_TARGET}'\n")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/cnoidal-identity.sh" CONTENT "${CNOIDAL_IDENTITY}" @ONLY)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# A checked build of everything, for the tests: -DCNOIDAL_SANITIZE=address (which also looks for
# undefined behaviour) or -DCNOIDAL_SANITIZE=thread. It needs a build folder of its own, which
# scripts/sanitize.sh gives it. Never ship one.
set(CNOIDAL_SANITIZE "" CACHE STRING "Build with a sanitizer, for the tests: address or thread")
set_property(CACHE CNOIDAL_SANITIZE PROPERTY STRINGS "" address thread)
if(CNOIDAL_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "CNOIDAL_SANITIZE is set up for Clang and GCC only.")
    elseif(CNOIDAL_SANITIZE STREQUAL "address")
        set(CNOIDAL_SANITIZE_FLAGS -fsanitize=address,undefined)
    elseif(CNOIDAL_SANITIZE STREQUAL "thread")
        set(CNOIDAL_SANITIZE_FLAGS -fsanitize=thread)
    else()
        message(FATAL_ERROR "CNOIDAL_SANITIZE is \"${CNOIDAL_SANITIZE}\"; it can be address or thread.")
    endif()
    add_compile_options(${CNOIDAL_SANITIZE_FLAGS} -fno-omit-frame-pointer -g)
    add_link_options(${CNOIDAL_SANITIZE_FLAGS})
    # JUCE's own checks (jassert) as well, which a build that is not Debug leaves out: a failed one
    # writes "JUCE Assertion failure in <file>:<line>" and goes on, and scripts/sanitize.sh counts it
    add_compile_definitions(JUCE_LOG_ASSERTIONS=1)
endif()

# JUCE lives in ./JUCE (see scripts/bootstrap.sh). Override with -DJUCE_PATH=/path/to/JUCE.
set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Path to the JUCE framework")
if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_PATH}. Run scripts/bootstrap.sh first.")
endif()
add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)

if(APPLE)
    set(CNOIDAL_FORMATS AU VST3 Standalone)
else()
    set(CNOIDAL_FORMATS VST3 Standalone)
endif()

# ---------------------------------------------------------------------------------------------
# Engine: plain C++20, no JUCE. Everything that makes sound lives here.
# ---------------------------------------------------------------------------------------------
include(cmake/Sources.cmake)

# (A function, because the tests build a second copy of it as Intel code: see cmake/Tests.cmake.)
function(cnoidal_add_engine name)
    add_library(${name} STATIC ${CNOIDAL_ENGINE_SOURCES})
    target_include_directories(${name} PUBLIC "${CMAKE_SOURCE_DIR}/Source")
    target_compile_features(${name} PUBLIC cxx_std_20)
    # The same floating-point rules everywhere: no reordering of sums, multiply-adds may fuse
    # (/fp:contract is MSVC's -ffp-contract=fast; it needs Visual Studio 2022).
    if(MSVC)
        target_compile_options(${name} PRIVATE /W4 /fp:precise /fp:contract)
    else()
        target_compile_options(${name} PRIVATE
            -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion
            -fno-math-errno -fno-trapping-math -ffp-contract=fast)
    endif()
endfunction()
cnoidal_add_engine(cnoidal_engine)

# ---------------------------------------------------------------------------------------------
# Assets
# ---------------------------------------------------------------------------------------------
include(cmake/Licences.cmake)
# The factory presets go in as one compressed bank (Source/Plugin/FactoryBank.h), which
# `CnoidalTool presets Assets/Presets` writes together with the .cnopreset files kept for review.
juce_add_binary_data(CnoidalAssets
    NAMESPACE CnoidalAssets
    HEADER_NAME CnoidalAssets.h
    SOURCES
        Assets/Fonts/IBMPlexSansCondensed-Regular.ttf
        Assets/Fonts/IBMPlexSansCondensed-Medium.ttf
        Assets/Fonts/IBMPlexSansCondensed-SemiBold.ttf
        Assets/Fonts/IBMPlexSansCondensed-Bold.ttf
        Assets/Fonts/IBMPlexMono-Regular.ttf
        Assets/Fonts/IBMPlexMono-Medium.ttf
        Assets/Fonts/IBMPlexMono-SemiBold.ttf
        "Assets/Manual/Cnoidal Manual.html"
        "${CNOIDAL_LICENCES_FILE}"
        Assets/Assist/synonyms.txt
        Assets/Assist/clap-bank.bin
        Assets/Bank/factory.cnobank)
set_target_properties(CnoidalAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---------------------------------------------------------------------------------------------
# Plug-in
# ---------------------------------------------------------------------------------------------
# Text to sound talks to a model server on this computer over plain HTTP (127.0.0.1); the
# standalone application says so, so that the system lets it.
set(CNOIDAL_PLIST_EXTRA "")
if(CNOIDAL_ASSIST)
    set(CNOIDAL_PLIST_EXTRA "<key>NSAppTransportSecurity</key><dict><key>NSAllowsLocalNetworking</key><true/></dict>")
endif()

# JUCE turns the icon into the app's AppIcon.icns (and icon.ico) while CMake configures, not
# while it builds, so a changed icon has to configure again or old build folders keep the old one.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Icon/Cnoidal.png")

juce_add_plugin(Cnoidal
    VERSION                     ${PROJECT_VERSION}
    COMPANY_NAME                "${CNOIDAL_COMPANY_NAME}"
    PRODUCT_NAME                "${CNOIDAL_PRODUCT_NAME}"
    BUNDLE_ID                   ${CNOIDAL_BUNDLE_ID}
    PLUGIN_MANUFACTURER_CODE    ${CNOIDAL_MANUFACTURER_CODE}
    PLUGIN_CODE                 ${CNOIDAL_PLUGIN_CODE}
    COMPANY_COPYRIGHT           "${CNOIDAL_COPYRIGHT}"
    COMPANY_WEBSITE             "${CNOIDAL_SOURCE_URL}"
    DESCRIPTION                 "Hybrid wavetable, sample and granular synthesizer"
    ICON_BIG                    "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Icon/Cnoidal.png"
    FORMATS                     ${CNOIDAL_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    VST3_CATEGORIES             Instrument Synth
    MICROPHONE_PERMISSION_ENABLED FALSE
    PLIST_TO_MERGE              "<plist><dict><key>LSMinimumSystemVersion</key><string>${CMAKE_OSX_DEPLOYMENT_TARGET}</string>${CNOIDAL_PLIST_EXTRA}</dict></plist>"
    COPY_PLUGIN_AFTER_BUILD     ${CNOIDAL_COPY_AFTER_BUILD})

# Every bundle is signed whole once it is complete, so that a copy taken straight from the build
# (as CI keeps them, or scripts/install-local.sh installs them) passes `codesign --verify
# --strict`. JUCE signs the VST3 and only then writes moduleinfo.json into it, which breaks the
# seal; the Audio Unit, the CLAP and the standalone app carry only the linker's signature, over
# the binary alone, which the strict check fails ("code has no resources but signature indicates
# they must be present"). Signed again here, after JUCE's own steps (commands run in the order
# they were added; the copy that CNOIDAL_COPY_AFTER_BUILD makes comes before, and
# scripts/install-local.sh signs what it installs). With the identity given in
# CNOIDAL_SIGN_IDENTITY, or ad hoc ("-") by default. A release is signed again, with a Developer
# ID, by scripts/package-macos.sh, which verifies what it signed.
set(CNOIDAL_SIGN_IDENTITY "-" CACHE STRING "macOS: the codesign identity the built bundles are signed with (\"-\": ad hoc)")
function(cnoidal_sign_bundle target)
    if(APPLE AND TARGET ${target})
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND codesign --force --sign "${CNOIDAL_SIGN_IDENTITY}" "$<TARGET_BUNDLE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()
foreach(format_target Cnoidal_AU Cnoidal_VST3 Cnoidal_Standalone)
    cnoidal_sign_bundle(${format_target})
endforeach()

target_sources(Cnoidal PRIVATE ${CNOIDAL_PLUGIN_SOURCES} ${CNOIDAL_UI_SOURCES})
if(CNOIDAL_ASSIST)
    target_sources(Cnoidal PRIVATE ${CNOIDAL_ASSIST_SOURCES})
endif()
target_include_directories(Cnoidal PRIVATE Source)

target_compile_definitions(Cnoidal PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_MODAL_LOOPS_PERMITTED=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1
    CNOIDAL_ASSIST=$<BOOL:${CNOIDAL_ASSIST}>
    CNOIDAL_DEVELOPMENT=$<CONFIG:Debug>
    CNOIDAL_VERSION_STRING="${PROJECT_VERSION}"
    CNOIDAL_PRODUCT_NAME="${CNOIDAL_PRODUCT_NAME}"
    CNOIDAL_COMPANY_NAME="${CNOIDAL_COMPANY_NAME}"
    CNOIDAL_SOURCE_URL="${CNOIDAL_SOURCE_URL}")

target_link_libraries(Cnoidal
    PRIVATE
        cnoidal_engine
        CnoidalAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(CNOIDAL_BUILD_CLAP AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/clap-juce-extensions/CMakeLists.txt")
    add_subdirectory(clap-juce-extensions EXCLUDE_FROM_ALL)
    clap_juce_extensions_plugin(TARGET Cnoidal
        CLAP_ID "${CNOIDAL_BUNDLE_ID}"
        CLAP_FEATURES instrument synthesizer stereo)
    if(APPLE AND TARGET Cnoidal_CLAP)
        set_target_properties(Cnoidal_CLAP PROPERTIES
            MACOSX_BUNDLE_COPYRIGHT   "${CNOIDAL_COPYRIGHT}"
            MACOSX_BUNDLE_INFO_STRING "${CNOIDAL_PRODUCT_NAME} ${PROJECT_VERSION}")
        cnoidal_sign_bundle(Cnoidal_CLAP)
    endif()
endif()

# ---------------------------------------------------------------------------------------------
# Tests and tools
# ---------------------------------------------------------------------------------------------
if(CNOIDAL_BUILD_TESTS)
    include(cmake/Tests.cmake)
endif()
