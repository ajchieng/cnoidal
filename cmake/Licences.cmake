# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Gathers the licence texts of everything that ends up inside the binary into one file,
# "Cnoidal Licences.txt", which is built into the plug-in (the menu's "Licences" entry writes it
# out). It starts with Cnoidal's own notice and the GNU AGPL (./LICENSE), under which Cnoidal is
# released and JUCE is used. The third-party texts are read from the copies of the libraries
# that are actually compiled, so they always belong to the versions in use.
#
# Sets CNOIDAL_LICENCES_FILE.

set(CNOIDAL_LICENCES_FILE "${CMAKE_BINARY_DIR}/generated/Cnoidal Licences.txt")

set(_juce "${JUCE_PATH}/modules")
set(_clap "${CMAKE_CURRENT_SOURCE_DIR}/clap-juce-extensions")

# "Title | what it is used for | file" (no semicolons: they would split the entry). The first is
# Cnoidal's own licence, which is also the one JUCE is used under.
set(_parts
    "GNU Affero General Public License, version 3|The licence of ${CNOIDAL_PRODUCT_NAME} itself, and the one JUCE is used under.|${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
    "JUCE|The framework ${CNOIDAL_PRODUCT_NAME} is built on: plug-in formats, windows, drawing and audio files. Copyright (c) Raw Material Software Limited. https://juce.com. ${CNOIDAL_PRODUCT_NAME} uses it under the GNU AGPLv3. JUCE's own statement of its terms is below.|${JUCE_PATH}/LICENSE.md"
    "IBM Plex|The typefaces of the interface (IBM Plex Sans Condensed and IBM Plex Mono). Copyright (c) 2017 IBM Corp.|${CMAKE_CURRENT_SOURCE_DIR}/Assets/Fonts/IBM-Plex-LICENSE.txt"
    "VST 3 SDK|The VST3 plug-in format.|${_juce}/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt"
    "AudioUnitSDK|The Audio Unit plug-in format.|${_juce}/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt"
    "FLAC|Reading FLAC samples.|${_juce}/juce_audio_formats/codecs/flac/Flac Licence.txt"
    "Ogg Vorbis|Reading Ogg Vorbis samples.|${_juce}/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt"
    "zlib|Compression of saved sessions.|${_juce}/juce_core/zip/zlib/LICENSE"
    "libpng|Image decoding.|${_juce}/juce_graphics/image_formats/pnglib/LICENSE"
    "HarfBuzz|Text layout.|${_juce}/juce_graphics/fonts/harfbuzz/COPYING"
    "SheenBidi|Text layout.|${_juce}/juce_graphics/unicode/sheenbidi/LICENSE"
    "LAION-CLAP model (laion/clap-htsat-unfused)|ASK's sound search: the sound map built into the plug-in holds this model's text head and every factory sound as its audio half heard them, and the search runs its text half. By LAION (https://github.com/LAION-AI/CLAP). Not the CLAP plug-in format.|${CMAKE_CURRENT_SOURCE_DIR}/LICENSES/Apache-2.0.txt")

# CLAP is built only when asked for and fetched (the same test as in CMakeLists.txt), and only then
# is its code inside the plug-in.
if(CNOIDAL_BUILD_CLAP AND EXISTS "${_clap}/CMakeLists.txt")
    list(INSERT _parts 5
        "CLAP|The CLAP plug-in format.|${_clap}/clap-libs/clap/LICENSE"
        "clap-helpers|The CLAP plug-in format.|${_clap}/clap-libs/clap-helpers/LICENSE"
        "clap-juce-extensions|The CLAP plug-in format.|${_clap}/LICENSE.md")
endif()

set(_rule "================================================================================")
set(_text "${CNOIDAL_PRODUCT_NAME} ${PROJECT_VERSION}: licences and third-party software\n\n")
string(APPEND _text
    "${CNOIDAL_PRODUCT_NAME} is free software: you can redistribute it and/or modify it under the\n"
    "terms of the GNU Affero General Public License, version 3, as published by the Free Software\n"
    "Foundation. It is distributed in the hope that it will be useful, but without any warranty;\n"
    "without even the implied warranty of merchantability or fitness for a particular purpose.\n"
    "${CNOIDAL_COPYRIGHT}. The source code is at ${CNOIDAL_SOURCE_URL}\n\n"
    "Two terms are added under section 7 of that licence. It grants no rights under trademark law\n"
    "to the name ${CNOIDAL_PRODUCT_NAME} or to its logo, and a changed version must be marked as\n"
    "changed and must not be presented as the original. TRADEMARKS.md, with the source, says what\n"
    "that means in practice.\n\n"
    "The factory presets, wavetables and samples are dedicated to the public domain under CC0 1.0\n"
    "(https://creativecommons.org/publicdomain/zero/1.0/). The music, recordings and presets you\n"
    "make with ${CNOIDAL_PRODUCT_NAME} are yours: the licence covers the program, not what you make\n"
    "with it.\n\n"
    "${CNOIDAL_PRODUCT_NAME} contains the software listed below. Each part is used under its own\n"
    "licence, reproduced in full after this list. Everything that makes sound in\n"
    "${CNOIDAL_PRODUCT_NAME} (the synthesizer itself, its wavetables, samples and presets) was made\n"
    "for it and is not third-party material.\n\n"
    "libjpeg\n    This software is based in part on the work of the Independent JPEG Group.\n\n"
    "VST is a registered trademark of Steinberg Media Technologies GmbH. CLAP is a trademark of\n"
    "Bitwig GmbH. Audio Units, Logic Pro, GarageBand and MainStage are trademarks of Apple Inc.\n"
    "Other product names belong to their owners and are mentioned only to say what\n"
    "${CNOIDAL_PRODUCT_NAME} works with.\n\n")

set(_bodies "")
foreach(_part IN LISTS _parts)
    string(REPLACE "|" ";" _fields "${_part}")
    list(GET _fields 0 _title)
    list(GET _fields 1 _use)
    list(GET _fields 2 _file)
    if(EXISTS "${_file}")
        file(READ "${_file}" _body)
        # Unix line ends throughout: a checkout on Windows may give the texts "\r\n", and file(WRITE)
        # below turns every "\n" into "\r\n" there, which would leave those lines ending "\r\r\n".
        string(REPLACE "\r" "" _body "${_body}")
        string(STRIP "${_body}" _body)
        string(APPEND _text "${_title}\n    ${_use}\n\n")
        string(APPEND _bodies "${_rule}\n${_title}\n${_rule}\n\n${_body}\n\n\n")
    else()
        # A different JUCE or CLAP version may keep its licence elsewhere. A build that could be
        # given away stops here; a Debug build carries on and says what is missing. (Xcode and
        # Visual Studio pick Debug or Release only when building, so with them it always stops.)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            message(WARNING "Licence text for ${_title} not found at ${_file}; it is missing from ${CNOIDAL_LICENCES_FILE}")
        else()
            message(FATAL_ERROR "Licence text for ${_title} not found at ${_file}. Every copy given away must carry it: "
                                "find where this version keeps it and update cmake/Licences.cmake.")
        endif()
        string(APPEND _text "${_title}\n    ${_use} (Its licence text was not found when this copy was built.)\n\n")
    endif()
endforeach()

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
set(_all "${_text}\n${_bodies}")
set(_old "")
if(EXISTS "${CNOIDAL_LICENCES_FILE}")
    file(READ "${CNOIDAL_LICENCES_FILE}" _old)
    string(REPLACE "\r" "" _old "${_old}")       # (as written on Windows)
endif()
if(NOT _old STREQUAL _all)                       # do not touch the file (and trigger a rebuild) when nothing changed
    file(WRITE "${CNOIDAL_LICENCES_FILE}" "${_all}")
endif()
