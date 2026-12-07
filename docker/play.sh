#!/bin/bash
set -eu

# Docker's init process reaps descendants. Stop the session if a service exits.
pids=()
stop() {
    if (( ${#pids[@]} )); then
        kill "${pids[@]}" 2>/dev/null || true
        wait || true
    fi
}
trap stop EXIT
trap 'exit 0' TERM INT

# Xvfb reports readiness through -displayfd after binding its display socket.
coproc SCREEN { exec Xvfb "$DISPLAY" -screen 0 960x540x24 -nolisten tcp -displayfd 1; }
pids+=("$SCREEN_PID")
read -r display_number <&"${SCREEN[0]}"
[[ ":$display_number" == "$DISPLAY" ]]

x11vnc -noxdamage -display "$DISPLAY" -listen 127.0.0.1 -rfbport 5900 -forever -shared -nopw &
pids+=("$!")
websockify --web=/usr/share/novnc 6080 127.0.0.1:5900 &
pids+=("$!")
piper &
pids+=("$!")
wait -n "${pids[@]}"
