#!/bin/bash
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# Starts, stops or checks the language model that the text-to-sound prototype talks to
# (CnoidalTool ask, chat and ask-batch). Development only: nothing here ships.
#
#   scripts/ai-server.sh start      load the model and wait until it answers
#   scripts/ai-server.sh stop       stop it, which frees the memory it holds
#   scripts/ai-server.sh status
#
# Needs llama.cpp (brew install llama.cpp) and a model file. The server listens on this computer
# only (127.0.0.1); it needs no account, no key and no network connection.
#
#   CNOIDAL_AI_MODEL          the model file
#   CNOIDAL_AI_PORT           the port to try first (8090); another is taken if something holds it
#   CNOIDAL_AI_CONTEXT        how many tokens the model can hold at once (24576)
#   CNOIDAL_AI_IDLE_SECONDS   the model is unloaded after this long without a request (900; 0: never)
#   CNOIDAL_AI_RUN_DIR        where the process file and the log are kept
#
# The plug-in's START and STOP use the same options, the same folder and the same process file
# (Source/Assist/ModelServer.cpp), so the two agree about which server is "the" server.
set -euo pipefail

# Where the plug-in looks too (JUCE's folder for application data, which on Linux is ~/.config
# whatever XDG_CONFIG_HOME says).
case "$(uname -s)" in
    Darwin) DATA="$HOME/Library/Application Support" ;;
    *)      DATA="$HOME/.config" ;;
esac

MODEL="${CNOIDAL_AI_MODEL:-$DATA/Cnoidal/Models/Qwen3.6-27B-Q4_K_M.gguf}"
PREFERRED="${CNOIDAL_AI_PORT:-8090}"
CONTEXT="${CNOIDAL_AI_CONTEXT:-24576}"
IDLE="${CNOIDAL_AI_IDLE_SECONDS:-900}"

# A folder of your own, not the shared temporary folder: the process file says which process
# "stop" signals, so nobody else may be able to put one there.
RUN="${CNOIDAL_AI_RUN_DIR:-$DATA/Cnoidal/Run}"
PIDFILE="${RUN%/}/cnoidal-ai-server.pid"
LOG="${RUN%/}/cnoidal-ai-server.log"
KEYFILE="${RUN%/}/cnoidal-ai-server.key"            # the server asks for this key; only you can read it
STARTLOCK="${RUN%/}/cnoidal-ai-server.start"        # held while a server is begun (here or by the plug-in's START)

case "$IDLE" in ''|*[!0-9]*) IDLE=900 ;; esac
SLEEP_AFTER="$IDLE"
[ "$IDLE" -gt 0 ] || SLEEP_AFTER=-1                  # llama-server's own word for "never"

# When a process began, in seconds since 1970. Nothing (and failure) if there is no such process,
# or it has ended and is only waiting to be collected.
started_at() {
    local state text
    state="$(LC_ALL=C ps -o stat= -p "$1" 2> /dev/null)" || return 1
    case "$state" in ''|Z*|X*) return 1 ;; esac
    text="$(LC_ALL=C ps -o lstart= -p "$1" 2> /dev/null | sed 's/[[:space:]]*$//')" || return 1
    [ -n "$text" ] || return 1
    # (read in the same language ps wrote it in: in any other, the names of days and months fail)
    LC_ALL=C date -j -f '%a %b %d %T %Y' "$text" +%s 2> /dev/null || LC_ALL=C date -d "$text" +%s 2> /dev/null || return 1
}

# Linux: when a process began, in clock ticks since the system came up (the 22nd field of its
# stat; the name before it can hold spaces and brackets, so the fields are counted from the last
# ")"). Unlike the time in seconds, it does not move when the clock is set. Nothing elsewhere.
started_ticks() {
    [ -r "/proc/$1/stat" ] || return 1
    sed 's/.*) //' "/proc/$1/stat" 2> /dev/null | awk '{ print $20 }'
}

# The server's process number, if the process the file names is still the one that was started.
# The number alone is not enough: the system hands numbers out again, so after a crash the number
# on file can belong to any other program. The file also holds the moment the server began, and a
# process that did not begin then is not the server. It is never signalled.
running_pid() {
    [ -f "$PIDFILE" ] && [ ! -L "$PIDFILE" ] || return 1
    local pid recorded ticks now apart
    pid="$(sed -n '1p' "$PIDFILE")"
    recorded="$(sed -n 's/^started //p' "$PIDFILE" | sed -n '1p')"
    ticks="$(sed -n 's/^ticks //p' "$PIDFILE" | sed -n '1p')"
    case "$pid" in ''|*[!0-9]*) return 1 ;; esac
    case "$recorded" in ''|*[!0-9]*) return 1 ;; esac
    now="$(started_at "$pid")" || return 1
    case "$ticks" in
        ''|*[!0-9]*)
            apart=$(( now - recorded ))
            [ "${apart#-}" -le 2 ] || return 1 ;;
        *)
            [ "$(started_ticks "$pid")" = "$ticks" ] || return 1 ;;
    esac
    echo "$pid"
}

# The port the record names (servers started before ports were recorded used the usual one).
server_port() {
    local port
    port="$(sed -n 's/^port //p' "$PIDFILE" 2> /dev/null | sed -n '1p')"
    case "$port" in ''|*[!0-9]*) echo "$PREFERRED" ;; *) echo "$port" ;; esac
}

# The status code of /health on a port: 000 when nothing answers.
health_of() {
    curl -s -m 3 -o /dev/null -w '%{http_code}' "http://127.0.0.1:$1/health" 2> /dev/null || true
}
healthy() { [ "$(health_of "$1")" = 200 ]; }
answers() { [ "$(health_of "$1")" != 000 ]; }

# The usual port if nothing holds it, otherwise the next free one.
pick_port() {
    local port
    for port in $(seq "$PREFERRED" $(( PREFERRED + 200 ))); do
        if ! answers "$port" && { ! command -v lsof > /dev/null 2>&1 || ! lsof -nP -iTCP:"$port" -sTCP:LISTEN > /dev/null 2>&1; }; then
            echo "$port"
            return 0
        fi
    done
    return 1
}

case "${1:-}" in
    start)
        mkdir -p "$RUN"
        if [ -L "$RUN" ] || [ ! -d "$RUN" ] || [ ! -O "$RUN" ] || ! chmod 700 "$RUN"; then
            echo "$RUN has to be a folder of your own that nobody else can write to."
            exit 1
        fi
        umask 077

        # One START at a time, here or in the plug-in: between "is it running?" and the process file
        # being written, another would begin a second server that nothing knows about. The script
        # runs again holding the lock on descriptor 9 (perl, as macOS has no flock command), lets
        # go of it once the process file is written, and the server does not inherit it.
        if [ -z "${CNOIDAL_AI_START_LOCKED:-}" ]; then
            [ ! -L "$STARTLOCK" ] || { echo "$STARTLOCK is a link: remove it."; exit 1; }
            CNOIDAL_AI_START_LOCKED=1 exec perl -MFcntl=:flock -MPOSIX=dup2 -e '
                my $file = shift;
                open (my $lock, ">>", $file) or die "The start lock $file cannot be opened: $!\n";
                my $tries = 0;
                until (flock ($lock, LOCK_EX | LOCK_NB))
                {
                    die "Another START of the model is still under way.\n" if ++$tries > 300;
                    select (undef, undef, undef, 0.1);
                }
                dup2 (fileno ($lock), 9) or die "$!\n";
                exec @ARGV or die "$!\n";' "$STARTLOCK" "${BASH:-/bin/bash}" "$0" start
        fi

        if pid="$(running_pid)"; then
            echo "Already running (process $pid) at http://127.0.0.1:$(server_port)"
            exit 0
        fi
        if answers "$PREFERRED"; then
            echo "Something answers on port $PREFERRED that was not started from here or from Cnoidal. The model gets a port of its own."
        fi
        PORT="$(pick_port)" || { echo "No free port from $PREFERRED to $(( PREFERRED + 200 ))."; exit 1; }
        command -v llama-server > /dev/null 2>&1 || { echo "llama-server not found. Install it with: brew install llama.cpp"; exit 1; }
        [ -f "$MODEL" ] || { echo "No model file at $MODEL (set CNOIDAL_AI_MODEL to use another)"; exit 1; }

        mkdir -p "$RUN/Reads"                       # the model's saved read of Cnoidal's reference (Cnoidal keeps it there)
        rm -f "$PIDFILE" "$LOG" "$KEYFILE"
        head -c 24 /dev/urandom | od -An -tx1 | tr -d ' \n' > "$KEYFILE"
        echo >> "$KEYFILE"
        # The log is made here, closed to everybody else, before the server starts: the server's own
        # "> $LOG" below is opened by the forked child, which on a busy machine can run after the
        # process file is written, so that for a moment a running server had no log.
        : > "$LOG"

        # One request at a time, thinking switched off (the reply's own "plan" is where the model
        # reasons), and the sampling the model's makers suggest for answers without thinking.
        nohup llama-server -m "$MODEL" --host 127.0.0.1 --port "$PORT" -c "$CONTEXT" -np 1 \
            --reasoning off --top-k 20 --top-p 0.8 --sleep-idle-seconds "$SLEEP_AFTER" --api-key-file "$KEYFILE" \
            --slot-save-path "$RUN/Reads" > "$LOG" 2>&1 9>&- &
        pid=$!
        disown || true

        # which process it is: its number and the moment it began
        if ! began="$(started_at "$pid")"; then
            # (a server that cannot be written down would be one nothing can stop: it is not left running)
            kill "$pid" 2> /dev/null || true
            echo "llama-server ended at once, or which process it is could not be read. Last lines of $LOG:"
            tail -n 20 "$LOG" || true
            exit 1
        fi
        ticks="$(started_ticks "$pid" || true)"
        # written whole and then put in place, so that nobody reading it meanwhile sees half of it
        {
            printf '%s\nstarted %s\n' "$pid" "$began"
            case "$ticks" in ''|*[!0-9]*) ;; *) printf 'ticks %s\n' "$ticks" ;; esac
            printf 'idle %s\nport %s\nbegun script\n' "$IDLE" "$PORT"
        } > "$PIDFILE.new"
        mv -f "$PIDFILE.new" "$PIDFILE"
        exec 9>&-                                       # the next START may look now

        printf 'Loading %s ' "$(basename "$MODEL")"
        for _ in $(seq 1 180); do
            # ready means this server answers: something else on the port does not count
            if ! running_pid > /dev/null; then
                echo " failed. Last lines of $LOG:"
                tail -n 20 "$LOG" || true
                rm -f "$PIDFILE"
                exit 1
            fi
            if healthy "$PORT" && running_pid > /dev/null; then
                echo " ready at http://127.0.0.1:$PORT"
                exit 0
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
            for _ in $(seq 1 30); do running_pid > /dev/null || break; sleep 0.5; done
            if running_pid > /dev/null; then
                echo "It did not stop when asked (process $pid). The process file is kept, so that it can be stopped later."
                exit 1
            fi
            rm -f "$PIDFILE"
            echo "Stopped (process $pid)."
        else
            # whatever the file names is not the server (any more): it is left alone
            rm -f "$PIDFILE"
            if answers "$PREFERRED"; then
                echo "Something answers on port $PREFERRED, but it was not started from here or from Cnoidal: stop it where it was started."
                exit 1
            fi
            echo "Not running."
        fi
        ;;
    status)
        if pid="$(running_pid)"; then
            port="$(server_port)"
            if healthy "$port"; then echo "Running (process $pid) and ready at http://127.0.0.1:$port"; else echo "Running (process $pid) but not answering yet at http://127.0.0.1:$port"; fi
        else
            if answers "$PREFERRED"; then
                echo "Something answers on port $PREFERRED, but it was not started from here or from Cnoidal."
            else
                echo "Not running."
            fi
            exit 1
        fi
        ;;
    *)
        echo "usage: scripts/ai-server.sh start|stop|status"
        exit 2
        ;;
esac
