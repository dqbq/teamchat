#!/usr/bin/env python3
"""arch-06: CLI room-cursor wiring of tc_latest_message_id.

db-01's per-room poll cursor (0.16.0, #818) was facade-only:
proven by header_test.c but unreachable from the shipped CLI, so a
poller still had to walk messages to learn "anything after X".
`teamchat room-cursor <room>` wires it through
tc_open/tc_room_id_of/tc_latest_message_id (api-02 agent-counts
pattern). This guard seeds its own database through the CLI and
pins:

- an existing empty room prints cursor 0 (a valid since_id);
- the cursor is the room's own latest message id, with a second
  room's later posts never leaking into the first room's cursor;
- an unknown room name fails (nonzero, "no room <name>") even
  though the facade answers 0 for an unknown id -- the CLI names
  a room, matching every other CLI command;
- a missing room argument fails with usage, creating nothing.
"""
import os
import re
import subprocess

DB = '/tmp/arch06-room-cursor.db'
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


def posted_id(out):
    m = re.search(r'#(\d+)', out)
    assert m, out
    return int(m.group(1))


cli('init')
cli('agent', 'arch-06', 'architecture specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'arch-06', 'wire cursor')
cli('assign', 'annex', 'arch-06', 'second room task')

out = cli('room-cursor', 'lab').stdout.strip()
assert out == 'lab: latest #0', out

first = posted_id(cli('post', 'lab', 'arch-06', 'hello').stdout)
out = cli('room-cursor', 'lab').stdout.strip()
assert out == f'lab: latest #{first}', out

# Later posts in another room must not move lab's cursor.
annex = posted_id(cli('post', 'annex', 'arch-06', 'elsewhere').stdout)
assert annex > first, (first, annex)
out = cli('room-cursor', 'lab').stdout.strip()
assert out == f'lab: latest #{first}', out
out = cli('room-cursor', 'annex').stdout.strip()
assert out == f'annex: latest #{annex}', out

r = cli('room-cursor', 'ghost', ok=False)
assert r.returncode != 0, r
assert 'no room ghost' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

r = cli('room-cursor', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr, r.stderr
assert 'room-cursor' in r.stderr, r.stderr

# Failed lookups created no room: ghost still unknown, list exact.
r = cli('room-cursor', 'ghost', ok=False)
assert r.returncode != 0, r
rooms = cli('rooms').stdout
assert 'ghost' not in rooms, rooms

print('arch06-room-cursor-cli-ok')
