#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Installs the built plug-ins for the current user only (no administrator password needed):
#
#   ~/Library/Audio/Plug-Ins/Components/Cnoidal.component   Logic Pro, GarageBand, MainStage
#   ~/Library/Audio/Plug-Ins/VST3/Cnoidal.vst3              Ableton Live, Cubase, FL Studio, Studio One, Reaper ...
#   ~/Library/Audio/Plug-Ins/CLAP/Cnoidal.clap              Bitwig Studio, Reaper, Studio One ...
#
#   scripts/install-local.sh [build folder]      (default: build)
#
# When a universal build replaces a single-architecture one, run scripts/uninstall-macos.sh
# first and wait a few seconds: macOS keeps the old list of processor types for an Audio Unit
# that is swapped in place, and Intel hosts under Rosetta then do not see it.
set -euo pipefail
cd "$(dirname "$0")/.."

DIR="${1:-build}"
SRC="$DIR/Cnoidal_artefacts/Release"
DEST="$HOME/Library/Audio/Plug-Ins"
[ -d "$SRC" ] && [ -f "$DIR/cnoidal-identity.sh" ] || { echo "Nothing built in $DIR. Run scripts/build.sh first."; exit 1; }
. "$DIR/cnoidal-identity.sh"
NAME="$CNOIDAL_PRODUCT_NAME"

install_one() {      # <built bundle> <destination folder>
    [ -e "$1" ] || { echo "  skipped $(basename "$1") (not built)"; return; }
    mkdir -p "$2"
    rm -rf "$2/$(basename "$1")"
    cp -R "$1" "$2/"
    # A local, identity-free signature that seals the copied bundle. Releases are signed with a
    # Developer ID instead (scripts/package-macos.sh).
    codesign --force --sign - "$2/$(basename "$1")" > /dev/null 2>&1 || true
    echo "  installed $2/$(basename "$1")"
}

install_one "$SRC/AU/$NAME.component" "$DEST/Components"
install_one "$SRC/VST3/$NAME.vst3"    "$DEST/VST3"
install_one "$SRC/CLAP/$NAME.clap"    "$DEST/CLAP"

echo "Done. If Logic does not list $NAME, restart it; macOS rescans Audio Units when a host starts."
