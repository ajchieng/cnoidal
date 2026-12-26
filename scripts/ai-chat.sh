#!/bin/bash
# The text-to-sound prototype as one command: starts the model if it is not running, then opens
# the conversation in this terminal. Type a description, then follow-ups; /quit ends.
#
#   scripts/ai-chat.sh [--out <folder>]
#
# The model stays loaded afterwards so the next chat starts at once. It holds 17 to 20 GB of
# memory until you run: scripts/ai-server.sh stop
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
echo "The model is still loaded. Free its memory with: scripts/ai-server.sh stop"
