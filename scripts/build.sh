#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Configures and builds every format, then runs the tests.
#
#   scripts/build.sh                 native build in ./build
#   scripts/build.sh --universal     arm64 + x86_64 (macOS) in ./build-release, as shipped
#   scripts/build.sh --no-tests      skip the test run
#
# With the tests run, the build folder is configured with them (CNOIDAL_BUILD_TESTS=ON: a folder
# configured without them kept that setting, and ctest then found nothing and passed), and a run
# that finds no test fails. --no-tests leaves the setting as the folder has it.
set -euo pipefail
cd "$(dirname "$0")/.."

DIR=build
UNIVERSAL=OFF
TESTS=1
for arg in "$@"; do
    case "$arg" in
        --universal) UNIVERSAL=ON; DIR=build-release ;;
        --no-tests)  TESTS=0 ;;
        *) echo "Unknown option: $arg"; exit 2 ;;
    esac
done

GENERATOR=()
JOBS=()
if command -v ninja > /dev/null 2>&1; then
    GENERATOR=(-G Ninja)
else
    # CMake then drives make, and a bare --parallel is make -j with no limit: every file of JUCE,
    # the plug-in and the tools compiled at once, more than a Mac's memory holds.
    JOBS=("$(getconf _NPROCESSORS_ONLN)")
fi

WITH_TESTS=()
if [ "$TESTS" = 1 ]; then WITH_TESTS=(-DCNOIDAL_BUILD_TESTS=ON); fi

cmake -S . -B "$DIR" ${GENERATOR[@]+"${GENERATOR[@]}"} -DCMAKE_BUILD_TYPE=Release -DCNOIDAL_UNIVERSAL=$UNIVERSAL ${WITH_TESTS[@]+"${WITH_TESTS[@]}"}
cmake --build "$DIR" --config Release --parallel ${JOBS[@]+"${JOBS[@]}"}

if [ "$TESTS" = 1 ]; then
    (cd "$DIR" && ctest --output-on-failure --no-tests=error -C Release)
fi

echo
echo "Built into $DIR/Cnoidal_artefacts/Release:"
ls "$DIR/Cnoidal_artefacts/Release" | grep -v '\.a$' | sed 's/^/    /'
echo "Install for this user with scripts/install-local.sh ${DIR}"
