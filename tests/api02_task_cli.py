#!/usr/bin/env python3
"""api-02: CLI task wiring of tc_task_get (arch-01) as a read.

The by-id task getter was facade-only as a read: task-status
uses it only as an owner-order probe, so fetching one known
assignment by id still meant dumping `tasks` for its room and
grepping -- and the caller had to know the room, which the
getter does not need. `teamchat task <task-id>` wires it
through tc_open, printing through src/api/format
tc_api_task_line prefixed with the room id (mirror of api-01
`message`). This guard seeds its own database through the CLI
and pins:

- one task prints exactly, in "[room#id] agent [status]
  [task#id] text" shape, room resolved from the id alone (a
  second-room task needs no room name), status live (a
  task-status move is what the next fetch prints);
- an unknown id fails (nonzero, "no task #N", empty stdout)
  instead of printing nothing with exit 0;
- junk ids (0, negative, trailing junk, non-numeric, empty)
  are refused as invalid, never silently read as a number;
- missing or extra arguments fail with usage, never silently
  ignored;
- fetching and failed lookups change nothing (totals unchanged).
"""
import os
import subprocess

DB = '/tmp/api02-task.db'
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
cli('agent', 'api-02', 'api specialist')
cli('agent', 'peer', 'peer specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'api-02', 'wire task getter')
cli('assign', 'lab', 'peer', 'answer orders')
cli('assign', 'annex', 'api-02', 'second room task')

out = cli('task', '1').stdout
assert out == '[room#1] api-02 [assigned] [task#1] wire task getter\n', \
    repr(out)
out = cli('task', '3').stdout
assert out == '[room#2] api-02 [assigned] [task#3] second room task\n', \
    repr(out)

# Status is read live, not frozen at assignment.
cli('task-status', '1', 'working')
out = cli('task', '1').stdout
assert out == '[room#1] api-02 [working] [task#1] wire task getter\n', \
    repr(out)

# Unknown id fails, distinct from an empty listing.
r = cli('task', '999999', ok=False)
assert r.returncode != 0, r
assert 'no task #999999' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

# Junk ids refused, never parsed as a nearby number.
for bad in ('0', '-3', '1junk', 'abc', ''):
    r = cli('task', bad, ok=False)
    assert r.returncode != 0, (bad, r)
    assert 'invalid task id' in r.stderr, (bad, r.stderr)
    assert r.stdout == '', (bad, r.stdout)

for args in [('task',), ('task', '1', 'extra')]:
    r = cli(*args, ok=False)
    assert r.returncode != 0, r
    assert 'usage: teamchat task <task-id>' in r.stderr, r.stderr
    assert r.stdout == '', r.stdout

# Read-only: fetches and failed lookups changed nothing.
totals = cli('totals').stdout
assert totals == 'totals: 2 rooms, 2 agents, 0 messages, 3 tasks\n', \
    repr(totals)

print('api02-task-cli-ok')
