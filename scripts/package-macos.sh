#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Builds the release (universal: Apple silicon + Intel), runs the tests on it and wraps it in a
# macOS installer:
#
#   dist/Cnoidal-<version>-macOS.pkg
#   dist/Cnoidal-<version>-macOS.pkg.sha256     its checksum (a release, or --with-source)
#   dist/Cnoidal-<version>-source.tar.gz        the whole source of what it installs: this
#                                               repository at the tag, with JUCE and
#                                               clap-juce-extensions as pinned (the same)
#
# The installer lets the user pick Audio Unit, VST3, CLAP and the standalone application, and
# always adds the uninstaller, as /Library/Application Support/Cnoidal/Uninstall Cnoidal.command,
# with the licence texts beside it in Licences/ (each bundle carries the full text too).
#
# A release is made from a clean working tree whose commit is tagged v<version> (git tag v1.2.0),
# with all four formats built (CLAP needs ./clap-juce-extensions: scripts/bootstrap.sh), and
# only once every test passes. --not-a-release packages whatever is there, for trying the
# installer out; the file is then called Cnoidal-<version>-unreleased-macOS.pkg.
#
# Signing. Without any settings the bundles get a local ("ad-hoc") signature and the installer is
# unsigned: fine for your own machines, but on anyone else's macOS refuses to open it until they
# allow it in System Settings > Privacy & Security (Open Anyway). For a public release set all
# three (they need a paid Apple Developer account); some but not all of them is refused, since
# that gives an installer Gatekeeper rejects. Once notarized, the installer is checked as another
# Mac would check it, and removed if that fails:
#
#   SIGN_APP="Developer ID Application: Your Name (TEAMID)"
#   SIGN_INSTALLER="Developer ID Installer: Your Name (TEAMID)"
#   NOTARY_PROFILE="cnoidal-notary"     # created once with:
#                                       #   xcrun notarytool store-credentials cnoidal-notary \
#                                       #       --apple-id you@example.com --team-id TEAMID
#
#   SIGN_APP=... SIGN_INSTALLER=... NOTARY_PROFILE=... scripts/package-macos.sh
#
#   scripts/package-macos.sh --not-a-release --skip-build
#                                     package what is already in ./build-release (tested again);
#                                     a release is always built from its tagged commit
#   scripts/package-macos.sh --not-a-release --skip-build --skip-tests --build build
#                                     package another folder's universal build without testing it
#                                     again (what CI does, right after its own tests)
#   --with-source                     write the checksum and the source archive for a
#                                     --not-a-release too (a release always has them)
#
# Publishing is left to you: the script ends by printing the gh release command for the files.
#
# A release is built from JUCE and clap-juce-extensions exactly as scripts/bootstrap.sh pins them,
# with no local changes (scripts/bootstrap.sh --check), and with the names, codes and minimum macOS
# as CMakeLists.txt gives them now, whatever the build folder was configured with before.
#
# The names, codes and version come from the build (build-release/cnoidal-identity.sh, written by
# CMake from the block at the top of CMakeLists.txt). The installer is checked once it is written:
# what each package holds and where it goes, and the uninstaller it carries
# (Tests/package-test.sh).
set -euo pipefail
cd "$(dirname "$0")/.."

BUILD=build-release
ART="$BUILD/Cnoidal_artefacts/Release"
STAGE="$BUILD/package"
DIST=dist
SIGN_APP="${SIGN_APP:-}"
SIGN_INSTALLER="${SIGN_INSTALLER:-}"
NOTARY_PROFILE="${NOTARY_PROFILE:-}"
SKIP_BUILD=0
SKIP_TESTS=0
RELEASE=1
WITH_SOURCE=0
OTHER_BUILD=""
while [ $# -gt 0 ]; do
    case "$1" in
        --skip-build)     SKIP_BUILD=1 ;;
        --skip-tests)     SKIP_TESTS=1 ;;
        --not-a-release)  RELEASE=0 ;;
        --with-source)    WITH_SOURCE=1 ;;
        --build)          [ $# -gt 1 ] || { echo "--build needs a folder"; exit 2; }
                          OTHER_BUILD="$2"; shift ;;
        *) echo "Unknown option: $1"; exit 2 ;;
    esac
    shift
done

stop() { echo "Not packaged: $1"; exit 1; }

# ---- what may be packaged ----------------------------------------------------------------------
SIGNING_SET=0
for s in "$SIGN_APP" "$SIGN_INSTALLER" "$NOTARY_PROFILE"; do
    if [ -n "$s" ]; then SIGNING_SET=$((SIGNING_SET + 1)); fi
done
[ "$SIGNING_SET" = 0 ] || [ "$SIGNING_SET" = 3 ] \
    || stop "SIGN_APP, SIGN_INSTALLER and NOTARY_PROFILE are set $SIGNING_SET of 3: set all three, or none (see the top of this script)."

if [ "$RELEASE" = 1 ] && [ "$SKIP_BUILD" = 1 ]; then
    stop "--skip-build packages what was built before, perhaps from another commit: use it only with --not-a-release."
fi
if [ "$RELEASE" = 1 ] && [ "$SKIP_TESTS" = 1 ]; then
    stop "a release is packaged only once every test has passed on it: use --skip-tests only with --not-a-release."
fi
if [ -n "$OTHER_BUILD" ]; then
    [ "$RELEASE" = 0 ] && [ "$SKIP_BUILD" = 1 ] || stop "--build packages a folder built some other way: use it only with --not-a-release --skip-build."
    BUILD="$OTHER_BUILD"
    ART="$BUILD/Cnoidal_artefacts/Release"
    STAGE="$BUILD/package"
fi
if [ "$RELEASE" = 1 ] && [ -n "$(git status --porcelain)" ]; then
    git status --short | sed -n '1,20p'       # (not `head`: see verify() in scripts/bootstrap.sh)
    stop "the working tree has changes (above). Commit them, or use --not-a-release."
fi

# ./JUCE and ./clap-juce-extensions are fetched by scripts/bootstrap.sh and are not part of this
# repository, so the check above cannot see them. A release is built from exactly the commits it
# pins, unchanged: the source anyone can fetch from the tag, which the AGPL's source offer rests on.
if [ "$RELEASE" = 1 ]; then
    env -u JUCE_PATH scripts/bootstrap.sh --check || stop "JUCE or clap-juce-extensions is not the pinned, unchanged source (above)."
elif ! env -u JUCE_PATH scripts/bootstrap.sh --check > /dev/null 2>&1; then
    echo "Note: JUCE or clap-juce-extensions is not the pinned, unchanged source (scripts/bootstrap.sh --check says how); a release would stop here."
fi

# Without Ninja, CMake drives make, and a bare --parallel is then make -j with no limit: every
# file of JUCE, the plug-in and the tools compiled at once, more than a Mac's memory holds.
JOBS=()
if ! command -v ninja > /dev/null 2>&1; then JOBS=("$(sysctl -n hw.ncpu)"); fi

if [ "$SKIP_BUILD" = 0 ]; then
    GENERATOR=()
    if command -v ninja > /dev/null 2>&1; then GENERATOR=(-G Ninja); fi
    # Every option is given here, because a build folder remembers the options it was last
    # configured with: one that was once set up without the tests, or without the ASK page,
    # or with another JUCE, would otherwise be packaged that way. The product's identity and the
    # minimum macOS are cleared from the folder's memory (-U), so that they are read afresh from
    # CMakeLists.txt: a new copyright year or a raised minimum then reaches the bundles.
    IDENTITY=()
    for key in PRODUCT_NAME COMPANY_NAME BUNDLE_ID MANUFACTURER_CODE PLUGIN_CODE COPYRIGHT SOURCE_URL; do
        IDENTITY+=(-U "CNOIDAL_$key")
    done
    cmake -S . -B "$BUILD" ${GENERATOR[@]+"${GENERATOR[@]}"} "${IDENTITY[@]}" -U CMAKE_OSX_DEPLOYMENT_TARGET \
        -DCMAKE_BUILD_TYPE=Release -DCNOIDAL_UNIVERSAL=ON -DCNOIDAL_COPY_AFTER_BUILD=OFF -DJUCE_PATH="$PWD/JUCE" \
        -DCNOIDAL_BUILD_TESTS=ON -DCNOIDAL_ASSIST=ON -DCNOIDAL_BUILD_CLAP=ON -DCNOIDAL_SANITIZE= -DCNOIDAL_TEST_AS_INTEL=OFF
fi
# (and with --skip-build nothing is configured, so what the folder holds is read back)
cached() { sed -n "s/^$1:[A-Z]*=//p" "$BUILD/CMakeCache.txt" 2> /dev/null | head -1; }
for want in CMAKE_BUILD_TYPE=Release CNOIDAL_UNIVERSAL=ON CNOIDAL_BUILD_TESTS=ON CNOIDAL_ASSIST=ON CNOIDAL_BUILD_CLAP=ON CNOIDAL_SANITIZE=; do
    [ "$(cached "${want%%=*}")" = "${want#*=}" ] \
        || stop "$BUILD was configured with ${want%%=*}=$(cached "${want%%=*}"), and a package needs $want. Run this script without --skip-build."
done
[ -f "$BUILD/cnoidal-identity.sh" ] || stop "no $BUILD/cnoidal-identity.sh: build first, without --skip-build."
. "$BUILD/cnoidal-identity.sh"
NAME="$CNOIDAL_PRODUCT_NAME"
ID="$CNOIDAL_BUNDLE_ID"
VERSION="$CNOIDAL_VERSION"
MACOS_MIN="${CNOIDAL_MACOS_MIN:-$(cached CMAKE_OSX_DEPLOYMENT_TARGET)}"      # (a folder configured before CNOIDAL_MACOS_MIN was written)
[ -n "$MACOS_MIN" ] || stop "$BUILD does not say which macOS it was built for: build it again, without --skip-build."
[ -n "${CNOIDAL_SOURCE_URL:-}" ] || stop "$BUILD does not say where the source is published: build it again, without --skip-build."

if [ "$RELEASE" = 1 ] && ! git tag --points-at HEAD | grep -qx "v$VERSION"; then
    stop "this commit is not tagged v$VERSION. Tag it (git tag v$VERSION), or use --not-a-release."
fi
# The installer says the source is at CNOIDAL_SOURCE_URL: the same commit has to be there, under
# the same tag, or the source it points to is not the source of what it installs.
if [ "$RELEASE" = 1 ]; then
    PUBLISHED="$(GIT_TERMINAL_PROMPT=0 git ls-remote "$CNOIDAL_SOURCE_URL" "refs/tags/v$VERSION" "refs/tags/v$VERSION^{}" 2> /dev/null)" \
        || stop "could not reach $CNOIDAL_SOURCE_URL to see that v$VERSION is published there."
    printf '%s\n' "$PUBLISHED" | awk '{ print $1 }' | grep -qx "$(git rev-parse HEAD)" \
        || stop "v$VERSION at $CNOIDAL_SOURCE_URL is not this commit (or is not there): push the tag (git push origin v$VERSION) first."
fi

if [ "$SKIP_BUILD" = 0 ]; then
    cmake --build "$BUILD" --config Release --parallel ${JOBS[@]+"${JOBS[@]}"}
fi
for b in "AU/$NAME.component" "VST3/$NAME.vst3" "CLAP/$NAME.clap" "Standalone/$NAME.app"; do
    [ -e "$ART/$b" ] || stop "$ART/$b was not built (a CLAP build needs ./clap-juce-extensions: scripts/bootstrap.sh)."
done

if [ "$SKIP_TESTS" = 1 ]; then
    echo "Not testing the build (--skip-tests)."
else
    echo "Testing the build ..."
    (cd "$BUILD" && ctest --output-on-failure --no-tests=error -C Release) || stop "a test failed, or there were no tests to run (above)."
fi

OUT_NAME="$NAME-$VERSION-macOS.pkg"
SOURCE_NAME="$NAME-$VERSION-source"
if [ "$RELEASE" = 0 ]; then
    OUT_NAME="$NAME-$VERSION-unreleased-macOS.pkg"
    SOURCE_NAME="$NAME-$VERSION-unreleased-source"
fi
# What the user is told the source is: the tag for a release, the commit otherwise.
COMMIT="$(git rev-parse HEAD)"
if [ "$RELEASE" = 1 ]; then SOURCE_AT="the tag v$VERSION"; else SOURCE_AT="commit ${COMMIT:0:12}, not a release"; fi
LICENCES="$BUILD/generated/Cnoidal Licences.txt"      # (the name cmake/Licences.cmake gives it, whatever the product)
[ -f "$LICENCES" ] || stop "$LICENCES was not made by the build (cmake/Licences.cmake)."

echo "Packaging $NAME $VERSION"
rm -rf "$STAGE"; mkdir -p "$STAGE/au" "$STAGE/vst3" "$STAGE/clap" "$STAGE/app" "$STAGE/uninstaller/Licences" "$STAGE/pkg" "$STAGE/resources" "$DIST"
# Copied without extended attributes or quarantine: they would travel inside the installer as
# AppleDouble "._" files and be put back on the user's Mac (this Mac's provenance mark, say).
for b in "AU/$NAME.component:au" "VST3/$NAME.vst3:vst3" "CLAP/$NAME.clap:clap" "Standalone/$NAME.app:app"; do
    ditto --noextattr --noqtn "$ART/${b%%:*}" "$STAGE/${b##*:}/$(basename "${b%%:*}")"
    # every bundle carries the licence texts, wherever it is copied (signed with the rest below)
    cp "$LICENCES" "$STAGE/${b##*:}/$(basename "${b%%:*}")/Contents/Resources/Licences.txt"
done

# The licence texts, installed beside the uninstaller (which removes them with its folder): the
# AGPL, everything built into the program with its own licence, the notices and policies.
cp LICENSE "$STAGE/uninstaller/Licences/LICENSE.txt"
cp "$LICENCES" "$STAGE/uninstaller/Licences/$NAME Licences.txt"
for f in NOTICE.md THIRD-PARTY.md CONTENT-LICENSE.md TRADEMARKS.md LICENSES/CC0-1.0.txt; do
    [ -f "$f" ] || stop "$f is missing: it is installed with the licences."
    cp "$f" "$STAGE/uninstaller/Licences/"
done

# The uninstaller, with this build's names written into it.
UNINSTALLER="$STAGE/uninstaller/Uninstall $NAME.command"
{
    echo "#!/bin/bash"
    grep '^CNOIDAL_' "$BUILD/cnoidal-identity.sh"
    echo "CNOIDAL_IDENTITY_KNOWN=1"
    tail -n +2 scripts/uninstall-macos.sh
} > "$UNINSTALLER"
chmod 755 "$UNINSTALLER"
bash -n "$UNINSTALLER" || stop "the uninstaller does not parse."

# ---- sign the bundles --------------------------------------------------------------------
sign() {
    if [ -n "$SIGN_APP" ]; then
        codesign --force --timestamp --options runtime --sign "$SIGN_APP" "$1"
    else
        codesign --force --sign - "$1"
    fi
    codesign --verify --strict --all-architectures "$1"
}
for b in "$STAGE/au/$NAME.component" "$STAGE/vst3/$NAME.vst3" "$STAGE/clap/$NAME.clap" "$STAGE/app/$NAME.app"; do
    sign "$b"
    echo "  $(basename "$b"): $(lipo -archs "$b/Contents/MacOS/$NAME")"
done

# ---- one component package per format ------------------------------------------------------
# By default the installer "relocates": if it finds a bundle with the same identifier anywhere
# on the disk (a copy in a build folder, an application the user moved) it installs over that
# one instead of into the folder named here. Plug-ins have to land where hosts look, so that is
# switched off, as is the version check that would refuse to put an older release back.
component() {      # <folder> <install location> <identifier suffix>
    local plist="$STAGE/$3-components.plist" i=0
    pkgbuild --analyze --root "$STAGE/$1" "$plist" > /dev/null
    while /usr/libexec/PlistBuddy -c "Print :$i" "$plist" > /dev/null 2>&1; do
        for key in BundleIsRelocatable BundleIsVersionChecked; do
            /usr/libexec/PlistBuddy -c "Delete :$i:$key" "$plist" > /dev/null 2>&1 || true
            /usr/libexec/PlistBuddy -c "Add :$i:$key bool false" "$plist"
        done
        i=$((i + 1))
    done
    [ "$i" -gt 0 ] || stop "no bundle found in $STAGE/$1"
    pkgbuild --quiet --root "$STAGE/$1" --component-plist "$plist" --install-location "$2" \
             --identifier "$ID.$3" --version "$VERSION" "$STAGE/pkg/$3.pkg"
}
component au   "/Library/Audio/Plug-Ins/Components" au
component vst3 "/Library/Audio/Plug-Ins/VST3"       vst3
component clap "/Library/Audio/Plug-Ins/CLAP"       clap
component app  "/Applications"                      app
pkgbuild --quiet --root "$STAGE/uninstaller" --install-location "/Library/Application Support/$NAME" \
         --identifier "$ID.uninstaller" --version "$VERSION" "$STAGE/pkg/uninstaller.pkg"

# ---- the installer ---------------------------------------------------------------------------
cat > "$STAGE/resources/welcome.txt" <<TXT
$NAME $VERSION

A hybrid wavetable, sample and granular synthesizer.

This installer adds the plug-in formats you choose on the next page:

  Audio Unit    Logic Pro, GarageBand, MainStage
  VST3          Ableton Live, Cubase, FL Studio, Studio One, Reaper and others
  CLAP          Bitwig Studio, Reaper, Studio One and others
  Application   $NAME on its own, without a host

It also adds an uninstaller, which removes them again:
/Library/Application Support/$NAME/Uninstall $NAME.command

Requires macOS $MACOS_MIN or later, on Apple silicon or Intel.

$NAME is free software under the GNU Affero General Public License, version 3,
and comes with no warranty. Its source code is at $CNOIDAL_SOURCE_URL
($SOURCE_AT). The licence texts are installed in
/Library/Application Support/$NAME/Licences.

VST is a registered trademark of Steinberg Media Technologies GmbH. CLAP is a
trademark of Bitwig GmbH. Audio Units, Logic Pro, GarageBand and MainStage are
trademarks of Apple Inc. Other names are trademarks of their owners.
TXT

cat > "$STAGE/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$NAME $VERSION</title>
    <welcome file="welcome.txt" mime-type="text/plain"/>
    <options customize="always" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <volume-check>
        <allowed-os-versions>
            <os-version min="$MACOS_MIN"/>
        </allowed-os-versions>
    </volume-check>
    <domains enable_localSystem="true"/>
    <choices-outline>
        <line choice="au"/>
        <line choice="vst3"/>
        <line choice="clap"/>
        <line choice="app"/>
        <line choice="uninstaller"/>
    </choices-outline>
    <choice id="au" title="Audio Unit" description="For Logic Pro, GarageBand and MainStage."><pkg-ref id="$ID.au"/></choice>
    <choice id="vst3" title="VST3" description="For Ableton Live, Cubase, FL Studio, Studio One, Reaper and other VST3 hosts."><pkg-ref id="$ID.vst3"/></choice>
    <choice id="clap" title="CLAP" description="For Bitwig Studio, Reaper, Studio One and other CLAP hosts."><pkg-ref id="$ID.clap"/></choice>
    <choice id="app" title="Standalone application" description="$NAME on its own, in the Applications folder."><pkg-ref id="$ID.app"/></choice>
    <choice id="uninstaller" title="Uninstaller and licences" description="Always added: /Library/Application Support/$NAME/Uninstall $NAME.command removes $NAME again; the licence texts are beside it, in Licences." enabled="false" selected="true"><pkg-ref id="$ID.uninstaller"/></choice>
    <pkg-ref id="$ID.au" version="$VERSION">au.pkg</pkg-ref>
    <pkg-ref id="$ID.vst3" version="$VERSION">vst3.pkg</pkg-ref>
    <pkg-ref id="$ID.clap" version="$VERSION">clap.pkg</pkg-ref>
    <pkg-ref id="$ID.app" version="$VERSION">app.pkg</pkg-ref>
    <pkg-ref id="$ID.uninstaller" version="$VERSION">uninstaller.pkg</pkg-ref>
</installer-gui-script>
XML

OUT="$DIST/$OUT_NAME"
WROTE_SOURCE=0
rm -f "$OUT" "$OUT.sha256" "$DIST/$SOURCE_NAME.tar.gz"     # (nothing from an earlier run is left beside the new installer)
SIGN_ARGS=()      # (the ${X[@]+...} form below is what bash 3.2, as shipped with macOS, needs for an empty array)
if [ -n "$SIGN_INSTALLER" ]; then SIGN_ARGS=(--sign "$SIGN_INSTALLER" --timestamp); fi
productbuild --quiet --distribution "$STAGE/distribution.xml" --package-path "$STAGE/pkg" --resources "$STAGE/resources" \
             ${SIGN_ARGS[@]+"${SIGN_ARGS[@]}"} "$OUT"

# macOS's own installer tool has to accept what was just written
installer -dominfo -pkg "$OUT" 2> /dev/null | grep -q LocalSystem \
    || stop "the macOS installer does not accept $OUT: check distribution.xml in $STAGE"
# and it has to hold what it should, with an uninstaller that works
echo "Checking the installer ..."
if ! bash Tests/package-test.sh "$OUT" "$BUILD" "$STAGE/test"; then
    rm -f "$OUT"
    stop "the installer is not as it should be (above)."
fi

# ---- notarize ----------------------------------------------------------------------------------
# A signed installer that Apple did not accept is no release: it is removed, so that nothing under
# the release's name is left to be published by mistake.
if [ "$SIGNING_SET" = 3 ]; then
    echo "Sending the installer to Apple for notarization (this takes a few minutes) ..."
    if ! xcrun notarytool submit "$OUT" --keychain-profile "$NOTARY_PROFILE" --wait; then
        rm -f "$OUT"; stop "notarization failed (above; xcrun notarytool log <id> --keychain-profile $NOTARY_PROFILE says why)."
    fi
    if ! xcrun stapler staple "$OUT" || ! xcrun stapler validate "$OUT"; then
        rm -f "$OUT"; stop "the notarization ticket could not be stapled to the installer (above)."
    fi
    # as Gatekeeper on another Mac will judge it
    VERDICT="$(spctl --assess --type install -vv "$OUT" 2>&1 || true)"
    echo "$VERDICT"
    if ! printf '%s\n' "$VERDICT" | grep -q "source=Notarized Developer ID"; then
        rm -f "$OUT"; stop "Gatekeeper does not accept the installer as notarized (above)."
    fi
fi

# ---- the checksum and the source archive ----------------------------------------------------------
# The installer's Corresponding Source, whole, so that it does not depend on JUCE's and
# clap-juce-extensions' repositories staying where they are: this repository at the commit, and the
# two as bootstrap.sh pins them, with their submodules (for a release, checked unchanged above).
if [ "$RELEASE" = 1 ] || [ "$WITH_SOURCE" = 1 ]; then
    echo "Writing the checksum and the source archive ..."
    (cd "$DIST" && shasum -a 256 "$OUT_NAME" > "$OUT_NAME.sha256")
    SRC="$STAGE/source"
    rm -rf "$SRC"; mkdir -p "$SRC"
    archive() {      # <repository> <folder in the archive>
        git -C "$1" archive --format=tar --prefix="$SOURCE_NAME/$2" HEAD | tar -x -C "$SRC"
        git -C "$1" submodule foreach --recursive --quiet 'echo "$displaypath"' | while read -r sub; do
            git -C "$1/$sub" archive --format=tar --prefix="$SOURCE_NAME/$2$sub/" HEAD | tar -x -C "$SRC"
        done
    }
    archive . ""
    archive JUCE "JUCE/"
    archive clap-juce-extensions "clap-juce-extensions/"
    {
        echo "$NAME $VERSION, its complete source"
        echo
        if [ "$RELEASE" = 1 ]; then echo "$NAME at the tag v$VERSION (commit $COMMIT), from $CNOIDAL_SOURCE_URL"
        else echo "$NAME at commit $COMMIT (not a release), from $CNOIDAL_SOURCE_URL"; fi
        echo "JUCE at $(git -C JUCE rev-parse HEAD) (tag $(sed -n 's/^JUCE_TAG=//p' scripts/bootstrap.sh)), in JUCE/"
        echo "clap-juce-extensions at $(git -C clap-juce-extensions rev-parse HEAD), with its submodules, in clap-juce-extensions/"
        echo
        echo "These are the folders scripts/bootstrap.sh fetches into a clone of the repository; here they"
        echo "are already in place (they are not git clones, so bootstrap.sh --check does not apply). Build with:"
        echo "  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build"
    } > "$SRC/$SOURCE_NAME/SOURCE.txt"
    # (owned by no one in particular, not by whoever built it, and without macOS's "._" metadata files)
    COPYFILE_DISABLE=1 tar --no-mac-metadata --uid 0 --gid 0 --uname root --gname wheel \
        -czf "$DIST/$SOURCE_NAME.tar.gz" -C "$SRC" "$SOURCE_NAME"
    (cd "$DIST" && shasum -a 256 "$SOURCE_NAME.tar.gz" >> "$OUT_NAME.sha256")
    rm -rf "$SRC"
    WROTE_SOURCE=1
fi

echo
echo "Wrote $OUT ($(du -h "$OUT" | cut -f1 | tr -d ' '))"
if [ "$WROTE_SOURCE" = 1 ]; then
    echo "Wrote $DIST/$SOURCE_NAME.tar.gz ($(du -h "$DIST/$SOURCE_NAME.tar.gz" | cut -f1 | tr -d ' ')) and $DIST/$OUT_NAME.sha256"
fi
if [ "$SIGNING_SET" = 0 ]; then
    echo "Not signed with a Developer ID and not notarized: on another Mac, macOS refuses to open it until"
    echo "it is allowed in System Settings > Privacy & Security (Open Anyway). See the top of this script."
fi
if [ "$RELEASE" = 1 ]; then
    echo "Before publishing, run scripts/validate.sh $BUILD (pluginval and auval), and install it on another Mac."
    echo "Then publish it (it is not published by this script):"
    echo "  gh release create v$VERSION \"$OUT\" \"$DIST/$SOURCE_NAME.tar.gz\" \"$DIST/$OUT_NAME.sha256\" --title \"$NAME $VERSION\" --notes-file <notes>"
else
    echo "Not a release (--not-a-release): for trying out only."
    echo "Before publishing, run scripts/validate.sh $BUILD (pluginval and auval)."
fi
