#!/usr/bin/env python3
"""api-03: CLI room-show wiring of tc_room_get (arch-06).

The by-id room getter was facade-only: `rooms` lists every room
and room-counts/room-cursor answer numbers for one room, but
fetching one named room's own line (topic + message count)
still meant dumping the full listing and grepping -- and past
any future listing cap that walk can miss the room entirely.
`teamchat room-show <room>` wires tc_room_get through tc_open/
tc_room_id_of, printing through src/api/format tc_api_room_line
so the line is byte-shaped like `rooms` / /api/rooms (the same
printer agent-rooms uses). This guard seeds its own database
through the CLI and pins:

- one room prints exactly "<name>: <topic> (<n> messages)",
  only that room, message count live (a later post is what
  the next fetch prints) and per-room (another room's posts
  never inflate it);
- an existing empty room prints its line with 0 messages,
  exit 0 -- distinct from an unknown room;
- an unknown room name fails (nonzero, "no room <name>",
  empty stdout) like every other CLI command, and the failed
  lookup creates no room;
- strict parsing: a missing room argument and a stray extra
  argument both fail with usage instead of being ignored;
- fetching changes nothing (totals unchanged).
"""
import os
import subprocess

DB = '/tmp/api03-room-show.db'
for suf in ('', '-wal', '-shm'):
    try:
        os.remove(DB + suf)
    except FileNotFoundError:
        pass
env = dict(os.environ, TEAMCHAT_DB=DB)


def cli(*args, ok=True):
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode, r.stdout, r.stderr)
    return r


cli('init')
cli('agent', 'api-03', 'api specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('room', 'empty', 'no messages yet')
cli('assign', 'lab', 'api-03', 'wire room getter')
cli('assign', 'annex', 'api-03', 'annex task')
cli('post', 'lab', 'api-03', 'first verdict')
cli('post', 'annex', 'api-03', 'annex noise')
cli('post', 'annex', 'api-03', 'more annex noise')

out = cli('room-show', 'lab').stdout
assert out == 'lab: upgrade lab (1 messages)\n', repr(out)
out = cli('room-show', 'annex').stdout
assert out == 'annex: second room (2 messages)\n', repr(out)

# Existing empty room: its own line, zero count, exit 0.
out = cli('room-show', 'empty').stdout
assert out == 'empty: no messages yet (0 messages)\n', repr(out)

# Count is read live, not frozen at room creation.
cli('post', 'lab', 'api-03', 'second verdict')
out = cli('room-show', 'lab').stdout
assert out == 'lab: upgrade lab (2 messages)\n', repr(out)

# Unknown room fails, distinct from an empty room.
r = cli('room-show', 'ghost-room', ok=False)
assert r.returncode != 0, r
assert 'no room ghost-room' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

for args in [('room-show',), ('room-show', 'lab', 'extra')]:
    r = cli(*args, ok=False)
    assert r.returncode != 0, r
    assert 'usage: teamchat room-show <room>' in r.stderr, r.stderr
    assert r.stdout == '', r.stdout

# Read-only: fetches and failed lookups changed/created nothing.
totals = cli('totals').stdout
assert totals == 'totals: 3 rooms, 1 agents, 4 messages, 2 tasks\n', \
    repr(totals)
rooms = cli('rooms').stdout
assert 'ghost-room' not in rooms, rooms

print('api03-room-show-cli-ok')
