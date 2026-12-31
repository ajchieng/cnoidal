#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# The text-to-sound prototype as one command: starts the model if it is not running, then opens
# the conversation in this terminal. Type a description, then follow-ups; /quit ends.
#
#   scripts/ai-chat.sh [--out <folder>]
#
# Every reply is kept as a preset and an audio file in ~/Music/Cnoidal/AI Sessions (or the folder
# --out names), and /save files the sound in your own presets under AI.
#
# The model stays loaded afterwards so the next chat starts at once. It lets go of its memory
# after 15 minutes without a request, or at once with: scripts/ai-server.sh stop
set -euo pipefail
cd "$(dirname "$0")/.."

TOOL=build/CnoidalTool_artefacts/Release/CnoidalTool
if [ ! -x "$TOOL" ]; then
    echo "The development tool is not built yet. Build it with:"
    echo "    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build --target CnoidalTool"
    exit 1
fi

scripts/ai-server.sh start
"$TOOL" chat "$@"
echo
echo "The model is still loaded, and unloads after 15 minutes without a request. To free its memory now: scripts/ai-server.sh stop"
