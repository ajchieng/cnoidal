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

# "Title | what it is used for | file"
set(_parts
    "IBM Plex|The typefaces of the interface (IBM Plex Sans Condensed and IBM Plex Mono). Copyright (c) 2017 IBM Corp.|${CMAKE_CURRENT_SOURCE_DIR}/Assets/Fonts/IBM-Plex-LICENSE.txt"
    "VST 3 SDK|The VST3 plug-in format.|${_juce}/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt"
    "AudioUnitSDK|The Audio Unit plug-in format.|${_juce}/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt"
    "CLAP|The CLAP plug-in format.|${_clap}/clap-libs/clap/LICENSE"
    "clap-helpers|The CLAP plug-in format.|${_clap}/clap-libs/clap-helpers/LICENSE"
    "clap-juce-extensions|The CLAP plug-in format.|${_clap}/LICENSE.md"
    "FLAC|Reading FLAC samples.|${_juce}/juce_audio_formats/codecs/flac/Flac Licence.txt"
    "Ogg Vorbis|Reading Ogg Vorbis samples.|${_juce}/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt"
    "zlib|Compression of saved sessions.|${_juce}/juce_core/zip/zlib/LICENSE"
    "libpng|Image decoding.|${_juce}/juce_graphics/image_formats/pnglib/LICENSE"
    "HarfBuzz|Text layout.|${_juce}/juce_graphics/fonts/harfbuzz/COPYING"
    "SheenBidi|Text layout.|${_juce}/juce_graphics/unicode/sheenbidi/LICENSE")

set(_rule "================================================================================")
set(_text "${CNOIDAL_PRODUCT_NAME} ${PROJECT_VERSION}: licences\n\n")
string(APPEND _text
    "${CNOIDAL_COPYRIGHT}\n\n"
    "${CNOIDAL_PRODUCT_NAME} is free software: you can redistribute it and/or modify it under the\n"
    "terms of the GNU Affero General Public License, version 3, as published by the Free Software\n"
    "Foundation. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;\n"
    "without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.\n"
    "The licence is reproduced in full below. The source code is at\n"
    "${CNOIDAL_SOURCE_URL}\n\n"
    "${CNOIDAL_PRODUCT_NAME} also contains the third-party software listed below. Each part is used\n"
    "under its own licence, reproduced in full after the AGPL. Everything that makes sound in\n"
    "${CNOIDAL_PRODUCT_NAME} (the synthesizer itself, its wavetables, samples and presets) was made\n"
    "for it and is not third-party material.\n\n"
    "JUCE\n    The framework ${CNOIDAL_PRODUCT_NAME} is built on: plug-in formats, windows, drawing and\n"
    "    audio files. Copyright (c) Raw Material Software Limited, used under the GNU AGPL,\n"
    "    version 3 (the licence below). https://juce.com\n\n"
    "libjpeg\n    This software is based in part on the work of the Independent JPEG Group.\n\n")

set(_bodies "")
set(_own "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_own}")
if(EXISTS "${_own}")
    file(READ "${_own}" _body)
    string(STRIP "${_body}" _body)
    string(APPEND _bodies "${_rule}\nGNU Affero General Public License, version 3 (${CNOIDAL_PRODUCT_NAME} and JUCE)\n${_rule}\n\n${_body}\n\n\n")
else()
    message(WARNING "${_own} not found: the AGPL is missing from ${CNOIDAL_LICENCES_FILE}")
endif()
foreach(_part IN LISTS _parts)
    string(REPLACE "|" ";" _fields "${_part}")
    list(GET _fields 0 _title)
    list(GET _fields 1 _use)
    list(GET _fields 2 _file)
    if(EXISTS "${_file}")
        file(READ "${_file}" _body)
        string(STRIP "${_body}" _body)
        string(APPEND _text "${_title}\n    ${_use}\n\n")
        string(APPEND _bodies "${_rule}\n${_title}\n${_rule}\n\n${_body}\n\n\n")
    else()
        # A different JUCE or CLAP version may keep its licence elsewhere: say so instead of leaving it out silently.
        message(WARNING "Licence text for ${_title} not found at ${_file}; it is missing from ${CNOIDAL_LICENCES_FILE}")
        string(APPEND _text "${_title}\n    ${_use} (Its licence text was not found when this copy was built.)\n\n")
    endif()
endforeach()

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
set(_all "${_text}\n${_bodies}")
set(_old "")
if(EXISTS "${CNOIDAL_LICENCES_FILE}")
    file(READ "${CNOIDAL_LICENCES_FILE}" _old)
endif()
if(NOT _old STREQUAL _all)                       # do not touch the file (and trigger a rebuild) when nothing changed
    file(WRITE "${CNOIDAL_LICENCES_FILE}" "${_all}")
endif()
