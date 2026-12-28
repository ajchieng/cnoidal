#!/bin/bash
# Builds everything with a sanitizer, in a build folder of its own, and runs the tests in it.
#
#   scripts/sanitize.sh address      memory errors and undefined behaviour, in ./build-asan
#   scripts/sanitize.sh thread       data races, in ./build-tsan
#   scripts/sanitize.sh address -R engine     only the tests whose names match (passed on to ctest)
#
# Nothing appears on screen. A test can pass while a sanitizer printed a report, so the test log
# is searched afterwards: any report from Cnoidal's own code fails the run. Reports from inside
# the third-party code that JUCE carries (its FLAC and Ogg sources, for instance) are counted and
# shown, and do not fail it.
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
if command -v ninja > /dev/null 2>&1; then GENERATOR=(-G Ninja); fi

cmake -S . -B "$DIR" ${GENERATOR[@]+"${GENERATOR[@]}"} -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCNOIDAL_SANITIZE="$KIND" \
      ${JUCE_PATH:+-DJUCE_PATH="$JUCE_PATH"}
cmake --build "$DIR" --parallel

# A report must not be lost because a test went on afterwards: the address sanitizer stops at the
# first error anyway, and the others are told to print a stack so the report can be placed.
export UBSAN_OPTIONS="print_stacktrace=1"
export TSAN_OPTIONS="halt_on_error=0 second_deadlock_stack=1"
export ASAN_OPTIONS="detect_leaks=0"

STATUS=0
(cd "$DIR" && ctest --output-on-failure "$@") || STATUS=$?

LOG="$DIR/Testing/Temporary/LastTest.log"
OURS=0
THEIRS=0
if [ -f "$LOG" ]; then
    # one line per report: where it happened and what it was
    REPORTS="$(grep -E 'runtime error:|ERROR: AddressSanitizer|WARNING: ThreadSanitizer|ERROR: ThreadSanitizer' "$LOG" || true)"
    if [ -n "$REPORTS" ]; then
        THEIRS="$(printf '%s\n' "$REPORTS" | grep -c '/JUCE/modules/' || true)"
        OURS="$(printf '%s\n' "$REPORTS" | grep -vc '/JUCE/modules/' || true)"
        echo
        echo "Sanitizer reports in $LOG:"
        printf '%s\n' "$REPORTS" | sort | uniq -c | sort -rn | head -40 | sed 's/^/    /'
    fi
fi

echo
echo "ctest exit status $STATUS; sanitizer reports: $OURS in Cnoidal's code, $THEIRS inside JUCE's own sources"
if [ "$STATUS" != 0 ] || [ "$OURS" != 0 ]; then exit 1; fi
