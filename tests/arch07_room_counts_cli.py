#!/usr/bin/env python3
"""arch-07: CLI room-counts wiring of the public facade.

tc_count_room (arch-05) was facade-only: proven by header_test.c
but unreachable from the shipped CLI, while its mirror
tc_count_agent is CLI-live as agent-counts (api-02). A room load
check still needed raw SQL. `teamchat room-counts <room>` wires
it through tc_open/tc_room_id_of/tc_count_room. This guard seeds
its own database through the CLI and pins:

- exact counts (messages/tasks/members) with a second room's rows
  never leaking into the first room's totals;
- an existing empty room prints zeros, not an error;
- an unknown room name fails (nonzero, "no room <name>") even
  though the facade counts an unknown id as zeros -- the CLI
  names a room, matching every other CLI command;
- a missing room argument fails with usage, creating nothing.
"""
import os
import subprocess

DB = '/tmp/arch07-room-counts.db'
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
cli('agent', 'arch-07', 'architecture specialist')
cli('agent', 'peer', 'peer specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('room', 'empty', 'no rows yet')
cli('assign', 'lab', 'arch-07', 'wire room counts')
cli('assign', 'lab', 'peer', 'peer task')
cli('assign', 'annex', 'arch-07', 'second task')
cli('post', 'lab', 'arch-07', 'hello')
cli('post', 'lab', 'peer', 'peer hello')
cli('post', 'annex', 'arch-07', 'hello again')

out = cli('room-counts', 'lab').stdout.strip()
assert out == 'lab: 2 messages, 2 tasks, 2 members', out
out = cli('room-counts', 'annex').stdout.strip()
assert out == 'annex: 1 messages, 1 tasks, 1 members', out
out = cli('room-counts', 'empty').stdout.strip()
assert out == 'empty: 0 messages, 0 tasks, 0 members', out

r = cli('room-counts', 'ghost', ok=False)
assert r.returncode != 0, r
assert 'no room ghost' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

r = cli('room-counts', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr, r.stderr

# Failed lookups created no room: ghost still unknown, list exact.
r = cli('room-counts', 'ghost', ok=False)
assert r.returncode != 0, r
rooms = cli('rooms').stdout
assert 'ghost' not in rooms, rooms

print('arch07-room-counts-cli-ok')
