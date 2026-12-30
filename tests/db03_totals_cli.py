#!/usr/bin/env python3
"""db-03: CLI totals wiring of the public facade.

tc_count_totals (arch-05) was facade-only: proven by
header_test.c but unreachable from the shipped CLI, while its
per-room/per-agent mirrors are CLI-live as room-counts and
agent-counts. An operator checking the whole database before a
backup, deploy, or rotation verdict still needed raw SQL or
summing capped listings. `teamchat totals` wires it through
tc_open/tc_count_totals. This guard seeds its own database
through the CLI and pins:

- an empty (freshly initialised) database prints exact zeros,
  not an error;
- seeded rows across two rooms/agents are counted exactly once
  each in the global census;
- counting is read-only: a repeat call agrees and the room
  listing is unchanged afterwards;
- an extra argument is refused with usage instead of silently
  printing global numbers where per-room numbers were expected
  (room-counts is the per-room command), and creates nothing.
"""
import os
import subprocess

DB = '/tmp/db03-totals.db'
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
out = cli('totals').stdout.strip()
assert out == 'totals: 0 rooms, 0 agents, 0 messages, 0 tasks', out

cli('agent', 'db-03', 'database engineer')
cli('agent', 'peer', 'peer specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'db-03', 'wire totals')
cli('assign', 'annex', 'peer', 'peer task')
cli('assign', 'annex', 'db-03', 'second task')
cli('post', 'lab', 'db-03', 'hello')
cli('post', 'annex', 'peer', 'peer hello')
cli('post', 'annex', 'db-03', 'hello again')

out = cli('totals').stdout.strip()
assert out == 'totals: 2 rooms, 2 agents, 3 messages, 3 tasks', out

# Read-only: repeat agrees, nothing created by counting.
rooms_before = cli('rooms').stdout
out = cli('totals').stdout.strip()
assert out == 'totals: 2 rooms, 2 agents, 3 messages, 3 tasks', out
assert cli('rooms').stdout == rooms_before

# Extra argument refused: no silent global-for-room substitution.
r = cli('totals', 'lab', ok=False)
assert r.returncode != 0, r
assert 'usage: teamchat totals' in r.stderr, r.stderr
assert r.stdout == '', r.stdout
assert cli('rooms').stdout == rooms_before

print('db03-totals-cli-ok')
