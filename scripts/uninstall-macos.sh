#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Removes Cnoidal's plug-ins and application, says what could not be removed, and says what it
# leaves in place.
#
#   "/Library/Application Support/Cnoidal/Uninstall Cnoidal.command"   the copy the installer adds
#   scripts/uninstall-macos.sh [build folder]       from the source folder, with that build's names
#                                                   (default: build)
#
# Run as yourself it removes your own copies. The installer's copies, in /Library and
# /Applications, need an administrator: run it again with sudo in front. The exit status is 1 if
# anything could not be removed.
#
# Your presets, wavetables and samples (~/Music/Cnoidal) and the settings folder
# (~/Library/Application Support/Cnoidal: settings, controller assignments, and the text-to-sound
# model if you added it) are left alone; the last lines say where they are and how big they are.
set -uo pipefail

# The product's names: built into the installer's copy, otherwise read from the build folder.
if [ -z "${CNOIDAL_IDENTITY_KNOWN:-}" ]; then
    BUILD_DIR="${1:-build}"
    case "$BUILD_DIR" in /*) ;; *) BUILD_DIR="$(cd "$(dirname "$0")/.." && pwd)/$BUILD_DIR" ;; esac
    if [ ! -f "$BUILD_DIR/cnoidal-identity.sh" ]; then
        echo "No $BUILD_DIR/cnoidal-identity.sh: configure a build first (scripts/build.sh), or use the uninstaller that came with Cnoidal."
        exit 1
    fi
    . "$BUILD_DIR/cnoidal-identity.sh"
fi
NAME="$CNOIDAL_PRODUCT_NAME"

ROOT="${CNOIDAL_UNINSTALL_ROOT:-}"       # (only for this script's own test: a folder that stands in for /)
USER_HOME="$HOME"
if [ -n "${SUDO_USER:-}" ] && [ -z "$ROOT" ]; then
    USER_HOME="$(eval echo "~$SUDO_USER")"   # run with sudo: the home folder of the one who ran it
fi

FAILED=()
remove() {
    [ -e "$1" ] || [ -L "$1" ] || return 0
    if rm -rf "$1" 2> /dev/null && [ ! -e "$1" ]; then
        echo "removed $1"
    else
        echo "COULD NOT REMOVE $1"
        FAILED+=("$1")
    fi
}

for base in "$ROOT$USER_HOME/Library/Audio/Plug-Ins" "$ROOT/Library/Audio/Plug-Ins"; do
    remove "$base/Components/$NAME.component"
    remove "$base/VST3/$NAME.vst3"
    remove "$base/CLAP/$NAME.clap"
done
remove "$ROOT/Applications/$NAME.app"
remove "$ROOT$USER_HOME/Applications/$NAME.app"

if [ "$(id -u)" = 0 ] && [ -z "$ROOT" ]; then
    for part in au vst3 clap app uninstaller; do
        pkgutil --forget "$CNOIDAL_BUNDLE_ID.$part" > /dev/null 2>&1 && echo "forgot the installer's record $CNOIDAL_BUNDLE_ID.$part"
    done
fi

# This script itself, when it is the copy the installer put in /Library/Application Support.
OWN_FOLDER="$ROOT/Library/Application Support/$NAME"
if [ -d "$OWN_FOLDER" ] && [ "$(cd "$(dirname "$0")" && pwd)" = "$OWN_FOLDER" ]; then
    remove "$OWN_FOLDER"
fi

# What stays. (These two folder names are fixed in the source, whatever the product is called.)
LEFT=()
leave() {
    [ -e "$1" ] || return 0
    LEFT+=("  $1: $2 ($(du -sh "$1" 2> /dev/null | cut -f1 | tr -d ' '))")
}
leave "$ROOT$USER_HOME/Music/Cnoidal" "your own presets, wavetables and samples"
leave "$ROOT$USER_HOME/Library/Application Support/Cnoidal" "settings, controller assignments, and the text-to-sound model if you added it"
PIDFILE="$ROOT$USER_HOME/Library/Application Support/Cnoidal/Run/cnoidal-ai-server.pid"
if [ -f "$PIDFILE" ]; then
    PID="$(head -n 1 "$PIDFILE" | tr -d ' ')"
    case "$PID" in
        ''|*[!0-9]*) ;;
        *) if ps -p "$PID" -o comm= 2> /dev/null | grep -q llama-server; then
               LEFT+=("  the text-to-sound model's server, still running as process $PID: STOP on the ASK page ends it, or: kill $PID")
           fi ;;
    esac
fi
if [ ${#LEFT[@]} -gt 0 ]; then
    echo
    echo "Left in place (delete them yourself if you no longer want them):"
    printf '%s\n' "${LEFT[@]}"
fi

echo
if [ ${#FAILED[@]} -gt 0 ]; then
    if [ -z "${CNOIDAL_IDENTITY_KNOWN:-}" ]; then
        AGAIN="sudo \"$0\" \"$BUILD_DIR\""                    # (the same build folder: it says which names to remove)
    else
        AGAIN="sudo \"$0\""
    fi
    echo "${#FAILED[@]} item(s) could not be removed. Those in /Library and /Applications need an administrator: $AGAIN"
    exit 1
fi
echo "Done."
