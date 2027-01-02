#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# scripts/build.sh and scripts/sanitize.sh never pass having run no test: a build folder whose
# cache has the tests switched off, or a name given that matches no test, used to end with status
# 0 and nothing checked. They are run from a copy of the repository's scripts folder, with a
# stand-in for cmake that builds nothing and writes a test list (one test, "ok", when it is told
# CNOIDAL_BUILD_TESTS=ON, and none otherwise, as a folder configured without the tests has), and
# the real ctest. --no-tests still skips the tests and leaves the setting alone.
#
#   Tests/runner-test.sh <source folder> <scratch folder>
#
# The test works in a folder of its own inside the scratch folder (cnoidal-runner-test), and that
# is all it deletes.
set -uo pipefail
SOURCE="$1"; GIVEN="$2"
mkdir -p "$GIVEN" && GIVEN="$(cd "$GIVEN" && pwd)" || { echo "FAIL  the scratch folder $2 could not be made"; exit 1; }
WORK="$GIVEN/cnoidal-runner-test"
FAILURES=0
check() { if eval "$1"; then echo "ok    $2"; else echo "FAIL  $2"; FAILURES=$((FAILURES + 1)); sed 's/^/        /' "$WORK/out.txt"; fi; }
command -v ctest > /dev/null || { echo "SKIP: no ctest"; exit 0; }

rm -rf "$WORK"
mkdir -p "$WORK/repo/scripts" "$WORK/bin"
cp "$SOURCE/scripts/build.sh" "$SOURCE/scripts/sanitize.sh" "$WORK/repo/scripts/"
CTEST="$(command -v ctest)"

# the stand-in for cmake: writes down how it was called, and for a configure writes the test list
cat > "$WORK/bin/cmake" << EOF
#!/bin/bash
echo "\$*" >> "$WORK/cmake-calls.txt"
dir=""; tests=0; prev=""
for a in "\$@"; do
    [ "\$prev" = "-B" ] && dir="\$a"
    [ "\$a" = "-DCNOIDAL_BUILD_TESTS=ON" ] && tests=1
    prev="\$a"
done
if [ -n "\$dir" ]; then
    mkdir -p "\$dir/Cnoidal_artefacts/Release/VST3"
    if [ "\$tests" = 1 ] || [ -f "\$dir/tests-on" ]; then
        touch "\$dir/tests-on"
        printf 'add_test(ok "/usr/bin/true")\\n' > "\$dir/CTestTestfile.cmake"
    else
        : > "\$dir/CTestTestfile.cmake"
    fi
fi
exit 0
EOF
chmod +x "$WORK/bin/cmake"
ln -s "$CTEST" "$WORK/bin/ctest"

run() {              # <script> [arguments]: status in status.txt, output in out.txt
    local script="$1"; shift
    : > "$WORK/cmake-calls.txt"
    (cd "$WORK/repo" && PATH="$WORK/bin:$PATH" bash "scripts/$script" "$@") > "$WORK/out.txt" 2>&1
    echo $? > "$WORK/status.txt"
}
status() { cat "$WORK/status.txt"; }
ran() { grep -Eq "tests passed, 0 tests failed out of [1-9]|100% tests passed" "$WORK/out.txt"; }

# ---- build.sh: a folder whose cache has the tests off
rm -rf "$WORK/repo/build"
mkdir -p "$WORK/repo/build"; : > "$WORK/repo/build/CTestTestfile.cmake"      # (configured before, without the tests)
run build.sh
check 'grep -q -- "-DCNOIDAL_BUILD_TESTS=ON" "$WORK/cmake-calls.txt" && [ "$(status)" = 0 ] && ran' \
      "build.sh configures the folder with the tests and runs them, whatever its cache said"

# ... and a folder that ends up with no test at all fails, rather than passing having run none
cat > "$WORK/bin/cmake.none" << EOF
#!/bin/bash
echo "\$*" >> "$WORK/cmake-calls.txt"
prev=""; for a in "\$@"; do [ "\$prev" = "-B" ] && { mkdir -p "\$a/Cnoidal_artefacts/Release/VST3"; : > "\$a/CTestTestfile.cmake"; }; prev="\$a"; done
exit 0
EOF
chmod +x "$WORK/bin/cmake.none"
mv "$WORK/bin/cmake" "$WORK/bin/cmake.some" && cp "$WORK/bin/cmake.none" "$WORK/bin/cmake"
rm -rf "$WORK/repo/build"
run build.sh
check '[ "$(status)" != 0 ]' "build.sh fails when ctest finds no test to run"
cp "$WORK/bin/cmake.some" "$WORK/bin/cmake"

# ---- build.sh --no-tests: no test run, and the setting left as the folder has it
rm -rf "$WORK/repo/build"
run build.sh --no-tests
check '[ "$(status)" = 0 ] && ! grep -q "CNOIDAL_BUILD_TESTS" "$WORK/cmake-calls.txt" && ! grep -q "tests passed" "$WORK/out.txt"' \
      "build.sh --no-tests runs no test and leaves CNOIDAL_BUILD_TESTS alone"

# ---- sanitize.sh: configured with the tests, and a name that matches none fails
rm -rf "$WORK/repo/build-asan"
mkdir -p "$WORK/repo/build-asan"; : > "$WORK/repo/build-asan/CTestTestfile.cmake"
run sanitize.sh address
check 'grep -q -- "-DCNOIDAL_BUILD_TESTS=ON" "$WORK/cmake-calls.txt" && [ "$(status)" = 0 ] && ran' \
      "sanitize.sh configures its folder with the tests and runs them"
run sanitize.sh address -R no-such-test
check '[ "$(status)" != 0 ]' "sanitize.sh with a name that matches no test fails"

rm -rf "$WORK"
echo
echo "$FAILURES failure(s)"
[ "$FAILURES" = 0 ]
