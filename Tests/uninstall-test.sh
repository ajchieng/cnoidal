#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# The uninstaller (scripts/uninstall-macos.sh), run on a folder that stands in for / and a home
# folder inside it, so nothing real is touched: it removes every copy and nothing else, says what
# it leaves, and when it cannot remove something it says so and exits with status 1.
#
#   Tests/uninstall-test.sh <uninstaller> <build folder> <scratch folder>
#
# The test works in a folder of its own inside the scratch folder (cnoidal-uninstall-test), and
# that is all it deletes, before and after: whatever else the folder given holds stays. (It used
# to delete the folder given, whole: the build folder, given by a slip, was gone.)
set -uo pipefail
SCRIPT="$1"; BUILD="$2"; GIVEN="$3"
MADE=0; [ -e "$GIVEN" ] || MADE=1
mkdir -p "$GIVEN" && GIVEN="$(cd "$GIVEN" && pwd)" || { echo "FAIL  the scratch folder $3 could not be made"; exit 1; }
WORK="$GIVEN/cnoidal-uninstall-test"
KEPT="$GIVEN/cnoidal-uninstall-test-keeps-this"       # stands for what a folder given by mistake holds
ROOT="$WORK/root"; FAKE_HOME="/Users/tester"
FAILURES=0
check() { if eval "$1"; then echo "ok    $2"; else echo "FAIL  $2"; FAILURES=$((FAILURES + 1)); fi; }
run() { HOME="$FAKE_HOME" CNOIDAL_UNINSTALL_ROOT="$ROOT" bash "$SCRIPT" "$BUILD" > "$WORK/out.txt" 2>&1; echo $? > "$WORK/status.txt"; }

. "$BUILD/cnoidal-identity.sh"
NAME="$CNOIDAL_PRODUCT_NAME"
chmod -R u+w "$WORK" 2> /dev/null; rm -rf "$WORK"
: > "$KEPT"
U="$ROOT$FAKE_HOME"
mkdir -p "$U/Library/Audio/Plug-Ins/Components/$NAME.component/Contents" "$U/Library/Audio/Plug-Ins/VST3/$NAME.vst3/Contents" \
         "$U/Library/Audio/Plug-Ins/CLAP/$NAME.clap/Contents" "$ROOT/Library/Audio/Plug-Ins/Components/$NAME.component/Contents" \
         "$ROOT/Library/Audio/Plug-Ins/VST3/$NAME.vst3/Contents" "$ROOT/Applications/$NAME.app/Contents" \
         "$ROOT/Library/Audio/Plug-Ins/Components/Other.component" "$U/Music/Cnoidal/Presets" "$U/Library/Application Support/Cnoidal"
echo '{}' > "$U/Library/Application Support/Cnoidal/Settings.json"

# ---- everything removable
run
check '[ "$(cat "$WORK/status.txt")" = 0 ]' "with nothing in the way it ends with status 0"
check '[ ! -e "$U/Library/Audio/Plug-Ins/Components/$NAME.component" ] && [ ! -e "$U/Library/Audio/Plug-Ins/VST3/$NAME.vst3" ] && [ ! -e "$U/Library/Audio/Plug-Ins/CLAP/$NAME.clap" ]' \
      "the user's Audio Unit, VST3 and CLAP are gone"
check '[ ! -e "$ROOT/Library/Audio/Plug-Ins/Components/$NAME.component" ] && [ ! -e "$ROOT/Library/Audio/Plug-Ins/VST3/$NAME.vst3" ] && [ ! -e "$ROOT/Applications/$NAME.app" ]' \
      "and so are the installer's copies and the application"
check '[ -e "$ROOT/Library/Audio/Plug-Ins/Components/Other.component" ] && [ -e "$U/Music/Cnoidal/Presets" ] && [ -e "$U/Library/Application Support/Cnoidal/Settings.json" ]' \
      "another plug-in, the user's sounds and the settings stay"
check 'grep -q "Left in place" "$WORK/out.txt" && grep -q "Music/Cnoidal: your own presets" "$WORK/out.txt" && grep -q "Application Support/Cnoidal: settings" "$WORK/out.txt"' \
      "and it says where the sounds and settings are"
check 'tail -n 1 "$WORK/out.txt" | grep -qx "Done."' "it ends with Done."

# ---- something that cannot be removed
mkdir -p "$ROOT/Applications/$NAME.app/Contents"
chmod a-w "$ROOT/Applications"
run
chmod u+w "$ROOT/Applications"
check '[ "$(cat "$WORK/status.txt")" = 1 ] && [ -e "$ROOT/Applications/$NAME.app" ]' "an application it may not remove is still there, and the status is 1"
check 'grep -q "COULD NOT REMOVE $ROOT/Applications/$NAME.app" "$WORK/out.txt" && grep -q "need an administrator: sudo" "$WORK/out.txt" && ! grep -qx "Done." "$WORK/out.txt"' \
      "it names what it could not remove, says how to, and does not say Done."

chmod -R u+w "$WORK" 2> /dev/null; rm -rf "$WORK"
check '[ -f "$KEPT" ]' "what the scratch folder held beside the test's own folder is still there"
rm -f "$KEPT"
if [ "$MADE" = 1 ]; then rmdir "$GIVEN" 2> /dev/null; fi       # (made by this test, and only if nothing else is in it)
echo "$FAILURES failed"
[ "$FAILURES" = 0 ]
