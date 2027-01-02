#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# scripts/install-local.sh, with a home folder of its own inside the scratch folder (nothing real is
# touched): a build installs and passes `codesign --verify --strict`, replacing what was installed;
# and an incomplete bundle, a copy, a signature, a check or a rename that fails ends with status 1
# and leaves the installed copy as it was. (It used to delete the installed copy first, hide the
# signing error, say "installed" and end with status 0.)
#
#   Tests/install-test.sh <install-local.sh> <build folder> <scratch folder>
#
# The test works in a folder of its own inside the scratch folder (cnoidal-install-test), and that
# is all it deletes. It copies the build's Audio Unit and VST3, and installs only into its own home.
set -uo pipefail
SCRIPT="$1"; BUILD="$2"; GIVEN="$3"
mkdir -p "$GIVEN" && GIVEN="$(cd "$GIVEN" && pwd)" || { echo "FAIL  the scratch folder $3 could not be made"; exit 1; }
WORK="$GIVEN/cnoidal-install-test"
FAILURES=0
check() { if eval "$1"; then echo "ok    $2"; else echo "FAIL  $2"; FAILURES=$((FAILURES + 1)); sed 's/^/        /' "$WORK/out.txt"; fi; }

. "$BUILD/cnoidal-identity.sh"
NAME="$CNOIDAL_PRODUCT_NAME"
ART="$BUILD/Cnoidal_artefacts/Release"
[ -d "$ART/AU/$NAME.component" ] && [ -d "$ART/VST3/$NAME.vst3" ] || { echo "SKIP: the Audio Unit and the VST3 are not built in $BUILD"; exit 0; }

rm -rf "$WORK"
HOME_="$WORK/home"
AU="$HOME_/Library/Audio/Plug-Ins/Components/$NAME.component"
VST3="$HOME_/Library/Audio/Plug-Ins/VST3/$NAME.vst3"
STUBS="$WORK/stubs"
mkdir -p "$HOME_" "$STUBS"

# a build folder of the test's own, holding copies of the real bundles, or an incomplete one
good="$WORK/build-good"; broken="$WORK/build-broken"; unsignable="$WORK/build-unsignable"
for b in "$good" "$broken" "$unsignable"; do
    mkdir -p "$b/Cnoidal_artefacts/Release/AU" "$b/Cnoidal_artefacts/Release/VST3"
    cp "$BUILD/cnoidal-identity.sh" "$b/"
done
cp -R "$ART/AU/$NAME.component" "$good/Cnoidal_artefacts/Release/AU/"
cp -R "$ART/VST3/$NAME.vst3" "$good/Cnoidal_artefacts/Release/VST3/"
mkdir -p "$broken/Cnoidal_artefacts/Release/AU/$NAME.component/Contents"       # an Info.plist that names a program that is not there
printf '<?xml version="1.0" encoding="UTF-8"?>\n<plist version="1.0"><dict><key>CFBundleExecutable</key><string>%s</string></dict></plist>\n' "$NAME" \
    > "$broken/Cnoidal_artefacts/Release/AU/$NAME.component/Contents/Info.plist"
mkdir -p "$unsignable/Cnoidal_artefacts/Release/AU/$NAME.component/Contents/MacOS"     # no Info.plist: codesign refuses it, as in the audit
echo "not a program" > "$unsignable/Cnoidal_artefacts/Release/AU/$NAME.component/Contents/MacOS/$NAME"

prior() {            # a copy that stands for the working installation
    rm -rf "$AU" "$VST3"
    mkdir -p "$AU/Contents" "$VST3/Contents"
    echo "the working installation" > "$AU/Contents/marker"
    echo "the working installation" > "$VST3/Contents/marker"
}
priorIntact() { [ "$(cat "$AU/Contents/marker" 2> /dev/null)" = "the working installation" ] && [ "$(cat "$VST3/Contents/marker" 2> /dev/null)" = "the working installation" ]; }
noStaging() { [ -z "$(find "$HOME_/Library/Audio/Plug-Ins" -maxdepth 2 -name ".*.installing.*" 2> /dev/null)" ]; }
run() {              # <build folder> [PATH to put first]
    local path="$PATH"
    [ $# -lt 2 ] || path="$2:$PATH"
    HOME="$HOME_" PATH="$path" bash "$SCRIPT" "$1" > "$WORK/out.txt" 2>&1
    echo $? > "$WORK/status.txt"
}
status() { cat "$WORK/status.txt"; }
stub() {             # <folder> <command> <body>: that command, in a folder of stubs of its own, runs the body (the real one is $REAL)
    mkdir -p "$STUBS/$1"
    printf '#!/bin/bash\nREAL=%s\n%s\n' "$(command -v "$2")" "$3" > "$STUBS/$1/$2"
    chmod +x "$STUBS/$1/$2"
}

# ---- a build installs, over what was there, and passes the strict check
prior
run "$good"
check '[ "$(status)" = 0 ] && ! [ -e "$AU/Contents/marker" ] && ! [ -e "$VST3/Contents/marker" ]' "a build installs over what was there, with status 0"
check 'codesign --verify --strict --all-architectures "$AU" 2> /dev/null && codesign --verify --strict --all-architectures "$VST3" 2> /dev/null' \
      "and what it installed passes codesign --verify --strict"
check 'noStaging' "and leaves no folder of its own behind"
rm -rf "$AU" "$VST3"
run "$good"
check '[ "$(status)" = 0 ] && codesign --verify --strict "$AU" 2> /dev/null' "with nothing installed before, it installs too"

# ---- an incomplete bundle: refused, and the installed copy stays
prior
run "$broken"
check '[ "$(status)" = 1 ] && priorIntact && noStaging && grep -q "FAILED $NAME.component" "$WORK/out.txt" && ! grep -q "installed $AU" "$WORK/out.txt"' \
      "a bundle whose program is missing is not installed: status 1, it says so, and the installed copy is as it was"
prior
run "$unsignable"
check '[ "$(status)" = 1 ] && priorIntact && noStaging && grep -q "FAILED $NAME.component" "$WORK/out.txt" && ! grep -q "installed $AU" "$WORK/out.txt"' \
      "a bundle codesign cannot sign is not installed: status 1, it says so, and the installed copy is as it was"

# ---- each step failing in turn
prior
stub copy-fails cp 'exit 1'
run "$good" "$STUBS/copy-fails"
check '[ "$(status)" = 1 ] && priorIntact && noStaging' "a copy that fails: status 1, the installed copies as they were"

prior
stub sign-fails codesign 'for a; do [ "$a" = "--sign" ] && { echo "signing refused" >&2; exit 1; }; done; [ "$1" = "--verify" ] && exit 1; exec "$REAL" "$@"'
run "$good" "$STUBS/sign-fails"
check '[ "$(status)" = 1 ] && priorIntact && noStaging && grep -q "could not sign" "$WORK/out.txt"' "a signature that fails: status 1, the installed copies as they were"

prior
stub verify-fails codesign 'for a; do [ "$a" = "--verify" ] && { echo "a sealed resource is missing or invalid" >&2; exit 1; }; done; exec "$REAL" "$@"'
run "$good" "$STUBS/verify-fails"
check '[ "$(status)" = 1 ] && priorIntact && noStaging && grep -q "does not pass" "$WORK/out.txt"' "a check that fails: status 1, the installed copies as they were"

prior
stub swap-fails mv 'case "$1" in *.installing.*/previous-*) exec "$REAL" "$@" ;; *.installing.*) exit 1 ;; *) exec "$REAL" "$@" ;; esac'
run "$good" "$STUBS/swap-fails"
check '[ "$(status)" = 1 ] && priorIntact && noStaging' "the new copy failing to move into place: status 1, the installed copies put back as they were"

prior
stub aside-fails mv 'case "$1" in *.installing.*) exec "$REAL" "$@" ;; *) exit 1 ;; esac'
run "$good" "$STUBS/aside-fails"
check '[ "$(status)" = 1 ] && priorIntact && noStaging' "the installed copy failing to move aside: status 1, nothing changed"

rm -rf "$WORK"
echo
echo "$FAILURES failure(s)"
[ "$FAILURES" = 0 ]
