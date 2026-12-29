#!/usr/bin/env python3
"""arch-10: CLI member-check wiring of the public facade.

tc_member_check (0.21.0, arch-08) was facade-only: proven by
header_test.c but unreachable from the shipped CLI, so asking
whether an agent is assigned to a room needed raw SQL or a
doomed post attempt. `teamchat member-check <room> <agent>`
wires it through tc_open/tc_room_id_of/tc_agent_id_of/
tc_member_check. This guard seeds its own database through the
CLI and pins:

- a member prints "member" and exits 0, in each room they were
  assigned to (membership is per-room, not global);
- an existing agent in a room they were never assigned to
  prints "not member" and exits 1, so scripts can gate on it;
- the check is read-only: it never joins, so the non-member's
  post afterwards is still refused, and a re-check still says
  not member;
- an unknown room or agent name fails (nonzero, "no room/agent
  <name>", empty stdout) even though the facade answers 0 for
  absent ids -- the CLI names both, matching every other CLI
  command, and creates nothing;
- missing arguments fail with usage.
"""
import os
import subprocess

DB = '/tmp/arch10-member-check.db'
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
cli('agent', 'arch-10', 'architecture specialist')
cli('agent', 'outsider', 'peer specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'arch-10', 'wire member check')
cli('assign', 'annex', 'arch-10', 'second task')
cli('assign', 'annex', 'outsider', 'annex only')

out = cli('member-check', 'lab', 'arch-10').stdout.strip()
assert out == 'arch-10 in lab: member', out
out = cli('member-check', 'annex', 'arch-10').stdout.strip()
assert out == 'arch-10 in annex: member', out
out = cli('member-check', 'annex', 'outsider').stdout.strip()
assert out == 'outsider in annex: member', out

# Per-room: outsider exists and is a member elsewhere, not here.
r = cli('member-check', 'lab', 'outsider', ok=False)
assert r.returncode == 1, r
assert r.stdout.strip() == 'outsider in lab: not member', r.stdout

# Read-only: the check did not join outsider to lab.
r = cli('post', 'lab', 'outsider', 'sneaking in', ok=False)
assert r.returncode != 0, r
assert 'not assigned' in r.stderr, r.stderr
r = cli('member-check', 'lab', 'outsider', ok=False)
assert r.returncode == 1, r
assert r.stdout.strip() == 'outsider in lab: not member', r.stdout

r = cli('member-check', 'ghost', 'arch-10', ok=False)
assert r.returncode != 0, r
assert 'no room ghost' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

r = cli('member-check', 'lab', 'nobody', ok=False)
assert r.returncode != 0, r
assert 'no agent nobody' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

r = cli('member-check', 'lab', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr, r.stderr
r = cli('member-check', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr, r.stderr

# Failed lookups created nothing.
rooms = cli('rooms').stdout
assert 'ghost' not in rooms, rooms
agents = cli('agents').stdout
assert 'nobody' not in agents, agents

print('arch10-member-check-cli-ok')
