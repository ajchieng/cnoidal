#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# What an installer written by scripts/package-macos.sh holds, taken apart without installing it:
# one package per format, each going where hosts look and never "relocated" over a copy of the
# bundle found elsewhere on the disk; the bundles signed and with the build's architectures; the
# build's minimum macOS in the installer's check and on its first page; and the uninstaller it
# carries, run on a folder that stands in for / (Tests/uninstall-test.sh), including the removal of
# its own folder when it is the installed copy. Nothing real is installed or removed.
#
#   Tests/package-test.sh <installer .pkg> <build folder> <scratch folder>
#
# The test works in a folder of its own inside the scratch folder (cnoidal-package-test), and that
# is all it deletes, before and after: whatever else the folder given holds stays.
set -uo pipefail
PKG="$1"; BUILD="$2"
HERE="$(cd "$(dirname "$0")" && pwd)"
MADE=0; [ -e "$3" ] || MADE=1
mkdir -p "$3" && GIVEN="$(cd "$3" && pwd)" || { echo "FAIL  the scratch folder $3 could not be made"; exit 1; }
WORK="$GIVEN/cnoidal-package-test"
KEPT="$GIVEN/cnoidal-package-test-keeps-this"         # stands for what a folder given by mistake holds
FAILURES=0
check() { if eval "$1"; then echo "ok    $2"; else echo "FAIL  $2"; FAILURES=$((FAILURES + 1)); return 1; fi; }

. "$BUILD/cnoidal-identity.sh"
NAME="$CNOIDAL_PRODUCT_NAME"; ID="$CNOIDAL_BUNDLE_ID"; VERSION="$CNOIDAL_VERSION"
MACOS_MIN="${CNOIDAL_MACOS_MIN:-$(sed -n 's/^CMAKE_OSX_DEPLOYMENT_TARGET:[A-Z]*=//p' "$BUILD/CMakeCache.txt" | head -1)}"
ART="$BUILD/Cnoidal_artefacts/Release"
chmod -R u+w "$WORK" 2> /dev/null; rm -rf "$WORK"; mkdir -p "$WORK"
: > "$KEPT"
X="$WORK/expanded"
pkgutil --expand "$PKG" "$X" > /dev/null 2>&1
check '[ -f "$X/Distribution" ]' "the installer comes apart, with its distribution file"

# <part> <install location> <bundle> <folder of the bundle in the build>
part() {
    local p="$1" where="$2" bundle="$3" folder="$4"
    local info="$X/$p.pkg/PackageInfo" files="$X/$p.pkg/files"
    mkdir -p "$files" && tar -xf "$X/$p.pkg/Payload" -C "$files" 2> /dev/null
    check '[ -f "$info" ] && grep -q "identifier=\"$ID.$p\"" "$info" && grep -q "version=\"$VERSION\"" "$info"' "$p: a package $ID.$p, version $VERSION"
    check 'grep -q "install-location=\"$where\"" "$info"' "$p: installed into $where"
    [ -n "$bundle" ] || return 0
    # (a bundle the installer may move to a copy it finds elsewhere is listed inside <relocate>,
    # one whose version it checks inside <bundle-version>: both are left empty)
    check 'grep -q "<bundle path=\"./$bundle\"" "$info" && grep -q "<relocate/>" "$info" && grep -q "<bundle-version/>" "$info"' \
          "$p: never moved over a copy found elsewhere, nor refused over a newer one"
    local exe="$files/$bundle/Contents/MacOS/$NAME" built="$ART/$folder/$bundle/Contents/MacOS/$NAME"
    check '[ -f "$exe" ] && [ "$(lipo -archs "$exe" 2> /dev/null)" = "$(lipo -archs "$built" 2> /dev/null)" ]' "$p: holds $bundle, built for $(lipo -archs "$built" 2> /dev/null)"
    check 'codesign --verify --strict --all-architectures "$files/$bundle" 2> /dev/null' "$p: and it is signed"
    check 'grep -q "GNU AFFERO GENERAL PUBLIC LICENSE" "$files/$bundle/Contents/Resources/Licences.txt" 2> /dev/null' "$p: and carries the licence texts"
}
# AppleDouble "._" files in a payload are put back on the user's Mac as attributes of the files
# beside them: quarantine, Finder info, the build's own. The one allowed is com.apple.provenance,
# which macOS adds to every file written by a process it tracks (a shell started by such an app)
# and does not let that process remove; pkgbuild records it whatever its options.
attributes() { python3 -I "$HERE/payload-attributes.py" "$X/$1.pkg/Payload" 2> /dev/null; }
for p in au vst3 clap app uninstaller; do
    check 'a="$(attributes $p)" && [ -z "$(grep -vx com.apple.provenance <<< "$a")" ]' \
          "$p: no file attributes carried to the user's Mac but macOS's provenance mark ($(attributes $p | tr '\n' ' '))"
done
part au   "/Library/Audio/Plug-Ins/Components"   "$NAME.component" AU
part vst3 "/Library/Audio/Plug-Ins/VST3"         "$NAME.vst3"      VST3
part clap "/Library/Audio/Plug-Ins/CLAP"         "$NAME.clap"      CLAP
part app  "/Applications"                        "$NAME.app"       Standalone
part uninstaller "/Library/Application Support/$NAME" ""           ""

check 'grep -q "<os-version min=\"$MACOS_MIN\"/>" "$X/Distribution" && grep -q "macOS $MACOS_MIN or later" "$X/Resources/welcome.txt"' \
      "the installer asks for macOS $MACOS_MIN, as the build does, and says so"
check 'grep -qF "$CNOIDAL_SOURCE_URL" "$X/Resources/welcome.txt" && grep -qE "the tag v$VERSION|commit [0-9a-f]{12}" "$X/Resources/welcome.txt"' \
      "its welcome page says where the source code is ($CNOIDAL_SOURCE_URL) and which version of it"
L="$X/uninstaller.pkg/files/Licences"
check 'grep -q "GNU AFFERO GENERAL PUBLIC LICENSE" "$L/LICENSE.txt" && grep -q "GNU AFFERO GENERAL PUBLIC LICENSE" "$L/$NAME Licences.txt" && grep -q "FLAC" "$L/$NAME Licences.txt" \
       && [ -f "$L/NOTICE.md" ] && [ -f "$L/THIRD-PARTY.md" ] && [ -f "$L/CONTENT-LICENSE.md" ] && [ -f "$L/TRADEMARKS.md" ] && [ -f "$L/CC0-1.0.txt" ]' \
      "the licence texts are installed beside the uninstaller"
check '[ "$(grep -c "<choice id=" "$X/Distribution")" = 5 ] && grep -q "<choice id=\"uninstaller\".*enabled=\"false\" selected=\"true\"" "$X/Distribution"' \
      "it offers the four formats, and always adds the uninstaller"

# ---- the uninstaller it carries
U="$X/uninstaller.pkg/files/Uninstall $NAME.command"
check '[ -x "$U" ] && grep -q "^CNOIDAL_IDENTITY_KNOWN=1" "$U" && grep -q "^CNOIDAL_PRODUCT_NAME=" "$U"' "the uninstaller can be run and carries the build's names"
bash "$HERE/uninstall-test.sh" "$U" "$BUILD" "$WORK/uninstall" > "$WORK/uninstall.txt" 2>&1
STATUS=$?
check '[ "$STATUS" = 0 ]' "and it removes every copy and nothing else (Tests/uninstall-test.sh)" || sed 's/^/      /' "$WORK/uninstall.txt"

# Run from where the installer puts it, it also removes its own folder.
ROOT="$WORK/root"; OWN="$ROOT/Library/Application Support/$NAME"
mkdir -p "$OWN" "$ROOT/Applications/$NAME.app/Contents"
cp "$U" "$OWN/"
HOME="/Users/tester" CNOIDAL_UNINSTALL_ROOT="$ROOT" bash "$OWN/Uninstall $NAME.command" > "$WORK/own.txt" 2>&1
STATUS=$?
check '[ "$STATUS" = 0 ] && [ ! -e "$OWN" ] && [ ! -e "$ROOT/Applications/$NAME.app" ] && grep -qx "removed $OWN" "$WORK/own.txt"' \
      "run from where it is installed, it removes the application and then its own folder" || sed 's/^/      /' "$WORK/own.txt"

chmod -R u+w "$WORK" 2> /dev/null; rm -rf "$WORK"
check '[ -f "$KEPT" ]' "what the scratch folder held beside the test's own folder is still there"
rm -f "$KEPT"
if [ "$MADE" = 1 ]; then rmdir "$GIVEN" 2> /dev/null; fi       # (made by this test, and only if nothing else is in it)
echo "$FAILURES failed"
[ "$FAILURES" = 0 ]
