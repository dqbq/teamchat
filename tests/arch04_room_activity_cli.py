#!/usr/bin/env python3
"""arch-04: CLI room-activity wiring of tc_rooms_by_activity.

The activity facade was header-only: rooms lists by id and
room-cursor answers for one named room, but "which room moved
last" (the never-stop loop's rotation question) needed a
room-cursor per room or raw SQL. `teamchat room-activity`
wires it through tc_open, most-recently-active first, empty
rooms last. This guard seeds its own database and pins:

- ordering by newest message id across rooms, not room id or
  message count (annex has the later-created room but the
  older latest message);
- an empty room prints "latest none", never a fake #0 author;
- extra arguments fail with usage, never silently ignored;
- the listing is read-only (totals unchanged).
"""
import os
import re
import subprocess

DB = '/tmp/arch04-room-activity.db'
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
cli('agent', 'arch-04', 'architecture')
cli('agent', 'peer', 'peer specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('room', 'quiet', 'empty room')
cli('assign', 'lab', 'arch-04', 'activity wiring')
cli('assign', 'lab', 'peer', 'answer orders')
cli('assign', 'annex', 'arch-04', 'second room task')
cli('post', 'lab', 'arch-04', 'first note')
cli('post', 'annex', 'arch-04', 'annex note')
cli('post', 'lab', 'peer', 'latest note')

lines = cli('room-activity').stdout.splitlines()
assert len(lines) == 3, lines
assert re.fullmatch(
    r'lab: 2 messages, latest #3 by agent#2 at .+', lines[0]), lines
assert re.fullmatch(
    r'annex: 1 messages, latest #2 by agent#1 at .+', lines[1]), lines
assert lines[2] == 'quiet: 0 messages, latest none', lines

r = cli('room-activity', 'lab', ok=False)
assert r.returncode != 0, r
assert 'usage: teamchat room-activity' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

totals = cli('totals').stdout
assert totals == 'totals: 3 rooms, 2 agents, 3 messages, 3 tasks\n', repr(totals)

print('arch04-room-activity-cli-ok')
