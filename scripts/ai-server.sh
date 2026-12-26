#!/bin/bash
# Starts, stops or checks the language model that the text-to-sound prototype talks to
# (CnoidalTool ask, chat and ask-batch). Development only: nothing here ships.
#
#   scripts/ai-server.sh start      load the model and wait until it answers
#   scripts/ai-server.sh stop       stop it, which frees the 17 to 20 GB of memory it holds
#   scripts/ai-server.sh status
#
# Needs llama.cpp (brew install llama.cpp) and a model file. The server listens on this computer
# only (127.0.0.1); it needs no account, no key and no network connection.
#
#   CNOIDAL_AI_MODEL     the model file
#   CNOIDAL_AI_PORT      port to listen on (8090)
#   CNOIDAL_AI_CONTEXT   how many tokens the model can hold at once (24576)
set -euo pipefail

MODEL="${CNOIDAL_AI_MODEL:-$HOME/Library/Application Support/Cnoidal/Models/Qwen3.6-27B-Q4_K_M.gguf}"
PORT="${CNOIDAL_AI_PORT:-8090}"
CONTEXT="${CNOIDAL_AI_CONTEXT:-24576}"
URL="http://127.0.0.1:$PORT"
STATE="${TMPDIR:-/tmp}"
PIDFILE="${STATE%/}/cnoidal-ai-server.pid"
LOG="${STATE%/}/cnoidal-ai-server.log"

running_pid() {
    [ -f "$PIDFILE" ] || return 1
    local pid
    pid="$(cat "$PIDFILE")"
    kill -0 "$pid" 2> /dev/null || return 1
    echo "$pid"
}

healthy() {
    curl -s -m 3 -o /dev/null -w '%{http_code}' "$URL/health" 2> /dev/null | grep -q '^200$'
}

case "${1:-}" in
    start)
        if pid="$(running_pid)"; then
            echo "Already running (process $pid) at $URL"
            exit 0
        fi
        command -v llama-server > /dev/null 2>&1 || { echo "llama-server not found. Install it with: brew install llama.cpp"; exit 1; }
        [ -f "$MODEL" ] || { echo "No model file at $MODEL (set CNOIDAL_AI_MODEL to use another)"; exit 1; }

        # One request at a time, thinking switched off (the reply's own "plan" is where the model
        # reasons), and the sampling the model's makers suggest for answers without thinking.
        nohup llama-server -m "$MODEL" --host 127.0.0.1 --port "$PORT" -c "$CONTEXT" -np 1 \
            --reasoning off --top-k 20 --top-p 0.8 > "$LOG" 2>&1 &
        echo $! > "$PIDFILE"
        disown || true

        printf 'Loading %s ' "$(basename "$MODEL")"
        for _ in $(seq 1 180); do
            if healthy; then
                echo " ready at $URL"
                exit 0
            fi
            if ! running_pid > /dev/null; then
                echo " failed. Last lines of $LOG:"
                tail -n 20 "$LOG"
                rm -f "$PIDFILE"
                exit 1
            fi
            printf '.'
            sleep 1
        done
        echo " still loading after 3 minutes. See $LOG"
        exit 1
        ;;
    stop)
        if pid="$(running_pid)"; then
            kill "$pid"
            for _ in $(seq 1 20); do kill -0 "$pid" 2> /dev/null || break; sleep 0.5; done
            echo "Stopped (process $pid)."
        else
            echo "Not running."
        fi
        rm -f "$PIDFILE"
        ;;
    status)
        if pid="$(running_pid)"; then
            if healthy; then echo "Running (process $pid) and ready at $URL"; else echo "Running (process $pid) but not answering yet at $URL"; fi
        else
            echo "Not running."
            exit 1
        fi
        ;;
    *)
        echo "usage: scripts/ai-server.sh start|stop|status"
        exit 2
        ;;
esac
