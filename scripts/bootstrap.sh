#!/bin/bash
# Fetches the two source dependencies into the project folder and checks the build tools.
# Safe to run again: what is already present is kept, and checked to be exactly the pinned commit
# (with its submodules), so a half-finished fetch or another version is never used unnoticed.
#
#   scripts/bootstrap.sh
#
# With JUCE_PATH set (the JUCE folder when it is not ./JUCE, as CMake's -DJUCE_PATH), that JUCE
# is checked instead of fetched.
set -euo pipefail
cd "$(dirname "$0")/.."

JUCE_TAG=8.0.13
JUCE_COMMIT=7c9d3783b127263d72bb65fe0a7e2dc8a02a7ac2       # what the tag named when it was pinned
CLAP_JUCE_COMMIT=cacbc07d54a86f35c2c4430ab37cdb57b6b746da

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
}

JUCE_DIR="${JUCE_PATH:-JUCE}"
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
