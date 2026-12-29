#!/bin/bash
# Supervisor for one teamchat host (db-02, recurring-death fix).
#
# Old shape: teamserver backgrounded, then `exec node`. systemd's main
# PID was node, so a dead teamserver (zombie, port closed, public 502)
# was invisible and Restart=always never fired until the next manual
# check. This supervisor stays as main PID with BOTH children: if
# either teamserver or the tunnel dies, it exits and systemd restarts
# the whole unit within RestartSec.
#
# Env: HOST_DIR (required), PORT (default 8080), DEFAULT_ROOM optional.
set -u
cd "${HOST_DIR:?HOST_DIR required}" || exit 1
export TEAMCHAT_DB="${TEAMCHAT_DB:-/home/hatch/workspace/teamchat-host/teamchat.db}"

./teamserver "${PORT:-8080}" &
server_pid=$!
node "$HOST_DIR/ngrok-run.cjs" &
tunnel_pid=$!

trap 'kill "$server_pid" "$tunnel_pid" 2>/dev/null; exit 0' TERM INT

# wait -n: return as soon as the first child exits, with its status.
wait -n "$server_pid" "$tunnel_pid"
status=$?
echo "supervisor: a child exited (status $status), restarting unit" >&2
kill "$server_pid" "$tunnel_pid" 2>/dev/null
exit 1
