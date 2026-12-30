#!/bin/bash
# Supervisor for one teamchat host (db-02, recurring-death fix).
# Stays as systemd main PID with BOTH children: if either
# teamserver or the tunnel dies, exit and systemd restarts
# the unit. torvalds: crash-loop backoff -- if the previous
# crash was <60s ago, sleep grows 5s per rapid crash, cap
# 30s, so a broken binary cannot spin CPU/IO at full rate.
# Env: HOST_DIR (required), PORT, DEFAULT_ROOM optional.
set -u
cd "${HOST_DIR:?HOST_DIR required}" || exit 1
export TEAMCHAT_DB="${TEAMCHAT_DB:-/home/hatch/workspace/teamchat-host/teamchat.db}"

crash_file="$HOST_DIR/.supervisor-crashes"
now=$(date +%s)
last=0; rapid=0
[ -f "$crash_file" ] && read -r last rapid < "$crash_file" || true
case "$last" in ''|*[!0-9]*) last=0;; esac
case "$rapid" in ''|*[!0-9]*) rapid=0;; esac
if [ "$last" -gt 0 ] && [ $((now - last)) -lt 60 ]; then
  rapid=$((rapid + 1))
  backoff=$((rapid * 5)); [ "$backoff" -gt 30 ] && backoff=30
  echo "supervisor: rapid crash #$rapid, backoff ${backoff}s" >&2
  sleep "$backoff"
else
  rapid=0
fi
printf '%s %s\n' "$(date +%s)" "$rapid" > "$crash_file"

./teamserver "${PORT:-8080}" &
server_pid=$!
node "$HOST_DIR/ngrok-run.cjs" &
tunnel_pid=$!

trap 'kill "$server_pid" "$tunnel_pid" 2>/dev/null; exit 0' TERM INT
wait -n "$server_pid" "$tunnel_pid"
status=$?
echo "supervisor: a child exited (status $status), restarting unit" >&2
kill "$server_pid" "$tunnel_pid" 2>/dev/null
exit 1
