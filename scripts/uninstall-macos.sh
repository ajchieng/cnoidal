#!/bin/bash
# Removes Cnoidal's plug-ins and application. Your own presets, wavetables and samples in
# ~/Music/Cnoidal are left alone.
#
#   scripts/uninstall-macos.sh           current user's copies
#   sudo scripts/uninstall-macos.sh      also the copies the installer put in /Library and /Applications
set -uo pipefail

remove() { if [ -e "$1" ]; then rm -rf "$1" && echo "removed $1"; fi; }

for base in "$HOME/Library/Audio/Plug-Ins" "/Library/Audio/Plug-Ins"; do
    remove "$base/Components/Cnoidal.component"
    remove "$base/VST3/Cnoidal.vst3"
    remove "$base/CLAP/Cnoidal.clap"
done
remove "/Applications/Cnoidal.app"
remove "$HOME/Applications/Cnoidal.app"

if [ "$(id -u)" = 0 ]; then
    for id in com.chieng.cnoidal.au com.chieng.cnoidal.vst3 com.chieng.cnoidal.clap com.chieng.cnoidal.app; do
        pkgutil --forget "$id" > /dev/null 2>&1 && echo "forgot installer receipt $id"
    done
fi
echo "Done."
