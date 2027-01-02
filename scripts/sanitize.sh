#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Builds everything with a sanitizer, in a build folder of its own, and runs the tests in it.
#
#   scripts/sanitize.sh address      memory errors and undefined behaviour, in ./build-asan
#   scripts/sanitize.sh thread       data races, in ./build-tsan
#   scripts/sanitize.sh address -R engine     only the tests whose names match (passed on to ctest)
#
# The folder is configured with the tests, and a run in which none is found (a name given that
# matches none) fails: it used to pass, having checked nothing.
#
# Nothing appears on screen. A test can pass while a sanitizer printed a report, so the test log
# is searched afterwards: any report fails the run, except one raised inside the third-party code
# that JUCE carries (FLAC, Ogg Vorbis, libpng, libjpeg, zlib, HarfBuzz, SheenBidi), which is
# counted and shown. A report in JUCE's own code counts: it is most often Cnoidal handing JUCE a
# bad value. So does a failed JUCE check (jassert), which this build writes to the log as "JUCE
# Assertion failure in <file>:<line>" (that third-party code has none of its own).
#
# One kind of failed check is let through with those third-party reports. The CLAP wrapper
# (clap-juce-extensions) marks what it does not handle yet with FIXME("..."), which fails a JUCE
# check on purpose the first time that line runs: its note on bypass fails one whenever the CLAP
# plug-in processes, in clap-smoke. Which lines hold such a note is read from the wrapper itself,
# so a check on any other line of it still counts.
#
# JUCE_PATH names the JUCE folder when it is not ./JUCE.
set -euo pipefail
cd "$(dirname "$0")/.."

KIND="${1:-}"
case "$KIND" in
    address) DIR=build-asan ;;
    thread)  DIR=build-tsan ;;
    *) echo "usage: scripts/sanitize.sh address|thread [ctest options]"; exit 2 ;;
esac
shift

GENERATOR=()
JOBS=()
if command -v ninja > /dev/null 2>&1; then
    GENERATOR=(-G Ninja)
else
    JOBS=("$(getconf _NPROCESSORS_ONLN)")      # (a bare --parallel under make has no limit)
fi

cmake -S . -B "$DIR" ${GENERATOR[@]+"${GENERATOR[@]}"} -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCNOIDAL_SANITIZE="$KIND" \
      -DCNOIDAL_BUILD_TESTS=ON ${JUCE_PATH:+-DJUCE_PATH="$JUCE_PATH"}
cmake --build "$DIR" --parallel ${JOBS[@]+"${JOBS[@]}"}

# A report must not be lost because a test went on afterwards: the address sanitizer stops at the
# first error anyway, and the others are told to print a stack so the report can be placed.
export UBSAN_OPTIONS="print_stacktrace=1"
export TSAN_OPTIONS="halt_on_error=0 second_deadlock_stack=1"
export ASAN_OPTIONS="detect_leaks=0"

STATUS=0
(cd "$DIR" && ctest --output-on-failure --no-tests=error "$@") || STATUS=$?

LOG="$DIR/Testing/Temporary/LastTest.log"
OURS=0
THEIRS=0
if [ -f "$LOG" ]; then
    # one line per report: where it happened and what it was
    REPORTS="$(grep -E 'runtime error:|ERROR: AddressSanitizer|WARNING: ThreadSanitizer|ERROR: ThreadSanitizer|JUCE Assertion failure' "$LOG" || true)"
    if [ -n "$REPORTS" ]; then
        THIRD_PARTY='/JUCE/modules/.*/(codecs/flac|codecs/oggvorbis|pnglib|jpglib|zip/zlib|fonts/harfbuzz|unicode/sheenbidi)/'
        # and the lines of the CLAP wrapper that hold a FIXME note (not the macro's definition)
        WRAPPER=clap-juce-extensions/src/wrapper/clap-juce-wrapper.cpp
        FIXMES=""
        if [ -f "$WRAPPER" ]; then
            FIXMES="$(grep -n 'FIXME(' "$WRAPPER" | grep -v '#define' | cut -d: -f1 | paste -s -d '|' - || true)"
        fi
        if [ -n "$FIXMES" ]; then
            THIRD_PARTY="$THIRD_PARTY|JUCE Assertion failure in clap-juce-wrapper\.cpp:($FIXMES)([^0-9]|\$)"
        fi
        THEIRS="$(printf '%s\n' "$REPORTS" | grep -Ec "$THIRD_PARTY" || true)"
        OURS="$(printf '%s\n' "$REPORTS" | grep -Evc "$THIRD_PARTY" || true)"
        echo
        echo "Sanitizer reports and failed JUCE checks in $LOG:"
        printf '%s\n' "$REPORTS" | sort | uniq -c | sort -rn | head -40 | sed 's/^/    /'
    fi
fi

echo
echo "ctest exit status $STATUS; sanitizer reports and failed JUCE checks: $OURS in Cnoidal's or JUCE's own code, $THEIRS let through (inside the third-party code JUCE carries, or at the CLAP wrapper's FIXME notes)"
if [ "$STATUS" != 0 ] || [ "$OURS" != 0 ]; then exit 1; fi
