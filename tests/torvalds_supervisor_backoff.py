#!/usr/bin/env python3
"""torvalds: supervisor crash-loop backoff guard.

Static contract over deploy/run-service.sh: crash state file,
60s rapid window, 5s-per-crash growth, 30s cap, both children
still supervised with wait -n, TERM/INT trap kept. A broken
binary must not restart-spin; a healthy start must not sleep.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
TEXT = (ROOT / "deploy" / "run-service.sh").read_text()

CHECKS = [
    ".supervisor-crashes",
    "-lt 60",
    "rapid * 5",
    "-gt 30",
    'wait -n "$server_pid" "$tunnel_pid"',
    "trap 'kill",
    "TERM INT",
]

def main():
    missing = [c for c in CHECKS if c not in TEXT]
    if missing:
        print("torvalds-supervisor-backoff FAIL missing:", missing)
        return 1
    # Backoff sleep must come before children start.
    if TEXT.index('sleep "$backoff"') > TEXT.index("./teamserver"):
        print("torvalds-supervisor-backoff FAIL: sleep after start")
        return 1
    print("torvalds-supervisor-backoff-ok")
    return 0

if __name__ == "__main__":
    sys.exit(main())
