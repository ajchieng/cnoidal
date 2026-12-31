# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# The tests save, rename and delete presets, samples and settings (`processor` deletes whole
# folders of them), so they never run in a user folder that holds anything: CNOIDAL_USER_DIR may be
# exported by someone who keeps their library on another disk. Nor in the real folder, nor when
# CNOIDAL_USER_DIR is not a full path (the plug-in's own code would then use the real folder).
#
#   cmake -DTOOL=<CnoidalTool> -DFOLDER=<scratch folder> -P Tests/user-folder-guard.cmake
#
# The folder is this test's own, so nothing of anyone's is at risk even without the guard. The runs
# name a case that does not exist (--only none), so that where a command reads --only, no case
# runs: the check is that the tool refuses before it starts.
set(failures 0)
function(expect ok what)
    if(${ok})
        message(STATUS "ok    ${what}")
    else()
        message(STATUS "FAIL  ${what}")
        math(EXPR n "${failures} + 1")
        set(failures ${n} PARENT_SCOPE)
    endif()
endfunction()

file(REMOVE_RECURSE "${FOLDER}")
file(MAKE_DIRECTORY "${FOLDER}/Library/Samples/Field Recordings" "${FOLDER}/Library/Presets/Pads")
file(WRITE "${FOLDER}/Library/Samples/Field Recordings/Mine.wav" "someone's own sample")
file(WRITE "${FOLDER}/Library/Presets/Pads/My Pad.cnopreset" "someone's own preset")

foreach(command processor user edits ui assist-check assist-server)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "CNOIDAL_USER_DIR=${FOLDER}/Library" "${TOOL}" ${command} --only none
                    RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE out TIMEOUT 120)
    set(refused FALSE)
    if(result EQUAL 2 AND out MATCHES "not empty")
        set(refused TRUE)
    endif()
    expect(refused "${command} refuses a CNOIDAL_USER_DIR that holds someone's files (status ${result}: ${out})")
endforeach()
set(kept FALSE)
if(EXISTS "${FOLDER}/Library/Samples/Field Recordings/Mine.wav" AND EXISTS "${FOLDER}/Library/Presets/Pads/My Pad.cnopreset")
    set(kept TRUE)
endif()
expect(kept "and every file in it is still there")

file(MAKE_DIRECTORY "${FOLDER}/Empty")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env "CNOIDAL_USER_DIR=${FOLDER}/Empty" "${TOOL}" processor --only none
                RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE out TIMEOUT 120)
set(used FALSE)
if(NOT out MATCHES "not empty")
    set(used TRUE)
endif()
expect(used "an empty folder is used (${out})")

execute_process(COMMAND "${TOOL}" processor --real-user-folder --only none
                RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE out TIMEOUT 120)
set(refused FALSE)
if(result EQUAL 2 AND out MATCHES "never runs in the real user folder")
    set(refused TRUE)
endif()
expect(refused "a test refuses --real-user-folder (status ${result}: ${out})")

execute_process(COMMAND "${CMAKE_COMMAND}" -E env "CNOIDAL_USER_DIR=Library" "${TOOL}" sample
                WORKING_DIRECTORY "${FOLDER}" RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE out TIMEOUT 120)
set(refused FALSE)
if(result EQUAL 2 AND out MATCHES "not a full path")
    set(refused TRUE)
endif()
expect(refused "any command refuses a CNOIDAL_USER_DIR that is not a full path (status ${result}: ${out})")

file(REMOVE_RECURSE "${FOLDER}")
if(failures GREATER 0)
    message(FATAL_ERROR "${failures} failed")
endif()
