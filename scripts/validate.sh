#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Runs every check that can run on this Mac, on the build in the given folder:
#
#   1. the project's own tests (ctest)
#   2. pluginval at its strictest level on the build's VST3 and Audio Unit
#   3. Apple's auval on the build's Audio Unit (what Logic runs before it accepts a plug-in)
#
#   scripts/validate.sh [--no-windows] [--full-bank] [build folder]      (default: build)
#
# ctest plays the factory bank in parts, side by side, and the near-copy search keeps what it has
# heard in the build folder. --full-bank also plays the whole bank in one run each and hears every
# sound afresh: slower, and the run to make before a release.
#
# The Audio Unit checks need the build's Audio Unit to be the installed one, so it is copied to
# ~/Library/Audio/Plug-Ins/Components first, replacing what is there. That is not done while
# Logic Pro, GarageBand or MainStage is running (a host with the old one open can be confused),
# nor while a copy in /Library could be the one that is found instead; those checks are then
# skipped.
#
# The project's own tests and auval show nothing on screen. pluginval is an application: it
# starts up and opens the plug-in's window for some of its tests, which gets in the way of
# whoever is working at the machine. --no-windows leaves it out.
#
# Exit status: 0 when every check ran and passed, 1 when one failed, 2 when none failed but some
# were skipped (the last line names them).
#
# pluginval is optional: brew install --cask pluginval
set -uo pipefail
cd "$(dirname "$0")/.."

NO_WINDOWS=0
FULL_BANK=0
DIR=""
for arg in "$@"; do
    case "$arg" in
        --no-windows) NO_WINDOWS=1 ;;
        --full-bank)  FULL_BANK=1 ;;
        -*) echo "Unknown option: $arg"; exit 2 ;;
        *)  [ -z "$DIR" ] || { echo "One build folder only (got $DIR and $arg)."; exit 2; }
            DIR="$arg" ;;
    esac
done
DIR="${DIR:-build}"
ART="$DIR/Cnoidal_artefacts/Release"
[ -f "$DIR/cnoidal-identity.sh" ] || { echo "No $DIR/cnoidal-identity.sh: configure and build first (scripts/build.sh)."; exit 1; }
. "$DIR/cnoidal-identity.sh"
NAME="$CNOIDAL_PRODUCT_NAME"
case "$ART" in /*) ;; *) ART="$PWD/$ART" ;; esac
BUILT_AU="$ART/AU/$NAME.component"
BUILT_VST3="$ART/VST3/$NAME.vst3"
INSTALLED_AU="$HOME/Library/Audio/Plug-Ins/Components/$NAME.component"
SYSTEM_AU="/Library/Audio/Plug-Ins/Components/$NAME.component"
PLUGINVAL="/Applications/pluginval.app/Contents/MacOS/pluginval"
for b in "$BUILT_AU" "$BUILT_VST3"; do
    [ -e "$b" ] || { echo "Missing $b: build first (scripts/build.sh)."; exit 1; }
done

FAILED=0
SKIPPED=()
step()   { echo; echo "== $1"; }
result() { if [ "$1" = 0 ]; then echo "   PASS  $2"; else echo "   FAIL  $2"; FAILED=1; fi; }
skip()   { echo "   SKIP  $1"; SKIPPED+=("$1"); }

step "Project tests"
# (--no-tests=error: a folder configured without the tests has none, and ctest would pass it)
(cd "$DIR" && ctest --output-on-failure --no-tests=error -C Release -j "$(sysctl -n hw.physicalcpu 2>/dev/null || echo 4)"); result $? "ctest"

if [ "$FULL_BANK" = 1 ]; then
    step "The whole factory bank, in one run each"
    TOOL="$DIR/CnoidalTool_artefacts/Release/CnoidalTool"
    for c in check repeat state; do "$TOOL" "$c" | tail -1; result "${PIPESTATUS[0]}" "$c (whole bank)"; done
    "$TOOL" similar | tail -1; result "${PIPESTATUS[0]}" "similar (every sound heard afresh)"
fi

step "The build's Audio Unit, installed for this user"
AU_READY=0
if pgrep -qf '\.app/Contents/MacOS/(Logic Pro( X)?|GarageBand|MainStage[^/]*)$'; then
    skip "Audio Unit checks (Logic Pro, GarageBand or MainStage is running: quit it, then run this again)"
elif [ -e "$SYSTEM_AU" ]; then
    skip "Audio Unit checks ($SYSTEM_AU is installed and could be found instead of the build: remove it with sudo scripts/uninstall-macos.sh)"
else
    mkdir -p "$(dirname "$INSTALLED_AU")"
    if rm -rf "$INSTALLED_AU" && ditto "$BUILT_AU" "$INSTALLED_AU"; then
        killall -9 AudioComponentRegistrar 2> /dev/null || true      # (so the system looks at it afresh)
        echo "   installed $INSTALLED_AU from $DIR"
        AU_READY=1
    else
        result 1 "installing the build's Audio Unit"
    fi
fi

step "pluginval, strictness 10"
if [ "$NO_WINDOWS" = 1 ]; then
    skip "pluginval (--no-windows)"
elif [ ! -x "$PLUGINVAL" ]; then
    skip "pluginval (not installed: brew install --cask pluginval)"
else
    "$PLUGINVAL" --strictness-level 10 --validate-in-process --timeout-ms 900000 --validate "$BUILT_VST3" | tail -3
    result "${PIPESTATUS[0]}" "pluginval VST3"
    if [ "$AU_READY" = 1 ]; then
        "$PLUGINVAL" --strictness-level 10 --validate-in-process --timeout-ms 900000 --validate "$INSTALLED_AU" | tail -3
        result "${PIPESTATUS[0]}" "pluginval Audio Unit"
    fi
fi

if [ "$AU_READY" = 1 ]; then
    step "auval"
    auval -v aumu "$CNOIDAL_PLUGIN_CODE" "$CNOIDAL_MANUFACTURER_CODE" | tail -4
    result "${PIPESTATUS[0]}" "auval"
fi

echo
if [ "$FAILED" != 0 ]; then
    echo "Some checks FAILED."
    exit 1
fi
if [ ${#SKIPPED[@]} -gt 0 ]; then
    echo "Nothing failed, but ${#SKIPPED[@]} check(s) did not run: $(printf '%s; ' "${SKIPPED[@]}" | sed 's/; $//')"
    exit 2
fi
echo "All checks passed."
exit 0
