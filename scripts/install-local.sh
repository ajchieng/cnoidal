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
#
# Each bundle is copied into a hidden folder beside where it goes, and checked there with
# `codesign --verify --strict`: a signature the build gave it that passes (ad hoc, or the identity
# given to CMake as CNOIDAL_SIGN_IDENTITY) is kept, and one that does not is replaced by a local,
# identity-free one first. Only a copy that passes takes the place of the one installed, which is
# moved aside for the swap and put back if the swap fails. An incomplete bundle (no program where
# its Info.plist says), or a copy, a signature, a check or a rename that fails, leaves the installed
# copy as it was, says so, and the script ends with status 1.
# (It used to delete the installed copy first, copy over it, sign with any error hidden, and say
# "installed" for a bundle that no host could load.) Releases are signed with a Developer ID
# instead (scripts/package-macos.sh).
set -euo pipefail
cd "$(dirname "$0")/.."

DIR="${1:-build}"
SRC="$DIR/Cnoidal_artefacts/Release"
DEST="$HOME/Library/Audio/Plug-Ins"
[ -d "$SRC" ] && [ -f "$DIR/cnoidal-identity.sh" ] || { echo "Nothing built in $DIR. Run scripts/build.sh first."; exit 1; }
. "$DIR/cnoidal-identity.sh"
NAME="$CNOIDAL_PRODUCT_NAME"

install_one() {      # <built bundle> <destination folder>; status 1 if it was not installed
    local built="$1" folder="$2" name stage="" aside="" out
    name="$(basename "$built")"
    [ -e "$built" ] || { echo "  skipped $name (not built)"; return 0; }
    failed() {
        echo "  FAILED $name: $1. The installed copy, if there is one, was left as it was."
        [ -z "$stage" ] || rm -rf "$stage"
        return 1
    }
    mkdir -p "$folder" || { failed "could not make $folder"; return 1; }
    stage="$(mktemp -d "$folder/.$name.installing.XXXXXX")" || { stage=""; failed "could not make a folder beside $folder/$name to copy it into"; return 1; }
    cp -R "$built" "$stage/$name" || { failed "could not copy it from $built"; return 1; }
    # (a bundle whose program is missing still signs, as one of resources alone, and passes the check)
    local program
    program="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$stage/$name/Contents/Info.plist" 2> /dev/null)" || program=""
    [ -n "$program" ] && [ -f "$stage/$name/Contents/MacOS/$program" ] && [ -x "$stage/$name/Contents/MacOS/$program" ] \
        || { failed "it is incomplete: the program its Info.plist names is not in Contents/MacOS"; return 1; }
    if ! codesign --verify --strict --all-architectures "$stage/$name" > /dev/null 2>&1; then
        out="$(codesign --force --sign - "$stage/$name" 2>&1)" || { failed "could not sign it ($out)"; return 1; }
    fi
    out="$(codesign --verify --strict --all-architectures "$stage/$name" 2>&1)" \
        || { failed "its signature does not pass codesign --verify --strict ($out)"; return 1; }

    # the swap: the installed copy aside, the new one in, and the old one back if that fails
    if [ -e "$folder/$name" ] || [ -L "$folder/$name" ]; then
        aside="$stage/previous-$name"
        mv "$folder/$name" "$aside" || { failed "could not move the installed copy aside"; return 1; }
    fi
    if ! mv "$stage/$name" "$folder/$name"; then
        if [ -n "$aside" ] && ! mv "$aside" "$folder/$name"; then
            echo "  FAILED $name: could not put it in place, nor put the installed copy back. That copy is at $aside."
            return 1
        fi
        failed "could not put it in place"
        return 1
    fi
    rm -rf "$stage"
    echo "  installed $folder/$name"
}

FAILED=0
install_one "$SRC/AU/$NAME.component" "$DEST/Components" || FAILED=1
install_one "$SRC/VST3/$NAME.vst3"    "$DEST/VST3"       || FAILED=1
install_one "$SRC/CLAP/$NAME.clap"    "$DEST/CLAP"       || FAILED=1

if [ "$FAILED" != 0 ]; then
    echo "Not everything was installed (above)."
    exit 1
fi
echo "Done. If Logic does not list $NAME, restart it; macOS rescans Audio Units when a host starts."
