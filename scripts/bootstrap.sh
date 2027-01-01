#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Fetches the two source dependencies into the project folder and checks the build tools.
# Safe to run again: what is already present is kept, and checked to be exactly the pinned commit
# (with its submodules) with no local changes, so a half-finished fetch, another version or a
# patched copy is never used unnoticed.
#
#   scripts/bootstrap.sh
#   scripts/bootstrap.sh --check     fetch nothing: only check what is there (scripts/package-macos.sh
#                                    runs this, so that a release is built from the published source)
#
# With JUCE_PATH set (the JUCE folder when it is not ./JUCE, as CMake's -DJUCE_PATH), that JUCE
# is checked instead of fetched.
set -euo pipefail
cd "$(dirname "$0")/.."

CHECK_ONLY=0
for arg in "$@"; do
    case "$arg" in
        --check) CHECK_ONLY=1 ;;
        *) echo "Unknown option: $arg"; exit 2 ;;
    esac
done

JUCE_TAG=8.0.18-security
JUCE_COMMIT=e929d107f59a7d14d826236bbe66fcc4ee46fdc8       # what the tag named when it was pinned
CLAP_JUCE_COMMIT=b37119e4ddf7da3cc386370ae51831c6b37c0333

need() { command -v "$1" > /dev/null 2>&1 || { echo "Missing '$1'. $2"; exit 1; }; }
need git   "Install the Xcode Command Line Tools: xcode-select --install"
need cmake "Install it with: brew install cmake"

# <folder> <commit> <name>: the folder is a clone at exactly that commit, with every submodule
# fetched and at the commit the parent names.
verify() {
    local head="" prefix
    # Its own clone, not a folder inside another one: then the folder's path inside the clone is
    # empty. (Asked of git rather than compared as paths, which Git for Windows writes as D:/...
    # where its bash writes /d/....)
    if prefix="$(git -C "$1" rev-parse --show-prefix 2> /dev/null)" && [ -z "$prefix" ]; then
        head="$(git -C "$1" rev-parse HEAD 2> /dev/null || true)"
    fi
    if [ "$head" != "$2" ]; then
        echo "$3 in $1 is at ${head:-no commit (not a git clone?)}, not the pinned $2."
        echo "Delete the folder and run scripts/bootstrap.sh again to fetch the pinned version."
        exit 1
    fi
    local submodules
    submodules="$(git -C "$1" submodule status --recursive 2> /dev/null | grep -E '^[-+U]' || true)"
    if [ -n "$submodules" ]; then
        echo "$3 in $1 has submodules missing or at other commits:"
        echo "$submodules"
        echo "Run: git -C \"$1\" submodule update --init --recursive (or delete the folder and run this again)."
        exit 1
    fi
    # Edited, added or deleted files, its submodules' included: a build from them would not be the
    # source anyone can fetch, which is what the AGPL's source offer for a release rests on.
    # (The first twenty, cut by sed, which reads to the end. `head` leaves after twenty lines, and
    # with thousands of changed files git then dies of a broken pipe: under pipefail that ended
    # this script right here, with status 141 and not a word.)
    local changes
    changes="$(git -C "$1" status --porcelain --ignore-submodules=none 2> /dev/null | sed -n '1,20p')"
    if [ -n "$changes" ]; then
        echo "$3 in $1 has local changes:"
        echo "$changes"
        echo "Undo them (git -C \"$1\" stash -u, or delete the folder and run this again)."
        exit 1
    fi
}

JUCE_DIR="${JUCE_PATH:-JUCE}"
if [ "$CHECK_ONLY" = 1 ]; then
    [ -f "$JUCE_DIR/CMakeLists.txt" ] || { echo "There is no JUCE in $JUCE_DIR: run scripts/bootstrap.sh."; exit 1; }
    verify "$JUCE_DIR" "$JUCE_COMMIT" "JUCE"
    [ -e clap-juce-extensions ] || { echo "There is no ./clap-juce-extensions: run scripts/bootstrap.sh."; exit 1; }
    verify clap-juce-extensions "$CLAP_JUCE_COMMIT" "clap-juce-extensions"
    echo "JUCE $JUCE_TAG and clap-juce-extensions are the pinned commits, with no local changes."
    exit 0
fi
if [ ! -f "$JUCE_DIR/CMakeLists.txt" ]; then
    [ -z "${JUCE_PATH:-}" ] || { echo "JUCE_PATH names $JUCE_PATH, and there is no JUCE there."; exit 1; }
    [ ! -e JUCE ] || { echo "./JUCE is there but holds no JUCE (an earlier fetch stopped half-way?). Delete it and run this again."; exit 1; }
    echo "Fetching JUCE $JUCE_TAG ..."
    git clone --depth 1 --branch "$JUCE_TAG" https://github.com/juce-framework/JUCE.git JUCE
fi
verify "$JUCE_DIR" "$JUCE_COMMIT" "JUCE"
echo "JUCE $JUCE_TAG ($JUCE_COMMIT) is in $JUCE_DIR."

if [ ! -e clap-juce-extensions ]; then
    echo "Fetching clap-juce-extensions ..."
    git clone https://github.com/free-audio/clap-juce-extensions.git clap-juce-extensions
    git -C clap-juce-extensions checkout --quiet "$CLAP_JUCE_COMMIT"
    git -C clap-juce-extensions submodule update --init --recursive
fi
verify clap-juce-extensions "$CLAP_JUCE_COMMIT" "clap-juce-extensions"
echo "clap-juce-extensions ($CLAP_JUCE_COMMIT) is in clap-juce-extensions, with its submodules."

if ! command -v ninja > /dev/null 2>&1; then
    echo "Note: Ninja is not installed. The build still works with 'make', only more slowly (brew install ninja)."
fi
echo "Ready. Next: scripts/build.sh"
