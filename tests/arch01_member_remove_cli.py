#!/usr/bin/env python3
"""arch-01: CLI member-remove wiring of the public facade.

tc_member_remove (0.22.0, arch-09) was facade-only: proven by
header_test.c but unreachable from the shipped CLI, so rotating
an agent out of a room needed raw SQL. `teamchat member-remove
<room> <agent>` wires it through tc_open/tc_room_id_of/
tc_agent_id_of, with tc_member_check first so the output can
truthfully distinguish a real removal from the idempotent
already-not-member case. This guard seeds its own database
through the CLI and pins:

- removing a member prints "removed from" and exits 0; a later
  member-check says not member (exit 1) and a post is refused;
- removing again (existing room+agent, not a member) prints
  "already not member" and still exits 0 -- goal-state
  idempotence is the facade contract, not a CLI failure;
- only the members row goes: prior messages and tasks survive,
  sibling-room membership is untouched (post there still works),
  and assign re-joins the agent to the room;
- an unknown room or agent name fails (nonzero, "no room/agent
  <name>", empty stdout) and removes/creates nothing, even
  though the facade answers TC_OK for absent ids;
- missing arguments fail with usage.
"""
import os
import subprocess

DB = '/tmp/arch01-member-remove.db'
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
cli('agent', 'arch-01', 'architecture specialist')
cli('agent', 'peer', 'peer specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'arch-01', 'wire member remove')
cli('assign', 'annex', 'arch-01', 'sibling task')
cli('assign', 'lab', 'peer', 'stay in lab')
cli('post', 'lab', 'arch-01', 'history before removal')

out = cli('member-remove', 'lab', 'arch-01').stdout.strip()
assert out == 'arch-01 removed from lab', out

r = cli('member-check', 'lab', 'arch-01', ok=False)
assert r.returncode == 1, r
assert r.stdout.strip() == 'arch-01 in lab: not member', r.stdout

r = cli('post', 'lab', 'arch-01', 'sneaking back', ok=False)
assert r.returncode != 0, r
assert 'not assigned' in r.stderr, r.stderr

# Idempotent: existing names, goal state already holds.
out = cli('member-remove', 'lab', 'arch-01').stdout.strip()
assert out == 'arch-01 not in lab: already not member', out

# Only the members row went: history, tasks, sibling room intact.
read = cli('read', 'lab').stdout
assert 'history before removal' in read, read
tasks = cli('tasks', 'lab').stdout
assert 'wire member remove' in tasks, tasks
assert 'stay in lab' in tasks, tasks
out = cli('member-check', 'annex', 'arch-01').stdout.strip()
assert out == 'arch-01 in annex: member', out
cli('post', 'annex', 'arch-01', 'still here')
out = cli('member-check', 'lab', 'peer').stdout.strip()
assert out == 'peer in lab: member', out

# Unknown names fail and remove/create nothing.
r = cli('member-remove', 'ghost', 'arch-01', ok=False)
assert r.returncode != 0, r
assert 'no room ghost' in r.stderr, r.stderr
assert r.stdout == '', r.stdout
r = cli('member-remove', 'lab', 'nobody', ok=False)
assert r.returncode != 0, r
assert 'no agent nobody' in r.stderr, r.stderr
assert r.stdout == '', r.stdout
rooms = cli('rooms').stdout
assert 'ghost' not in rooms, rooms
agents = cli('agents').stdout
assert 'nobody' not in agents, agents
out = cli('member-check', 'lab', 'peer').stdout.strip()
assert out == 'peer in lab: member', out

r = cli('member-remove', 'lab', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr, r.stderr
r = cli('member-remove', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr, r.stderr

# Assign re-joins after removal.
cli('assign', 'lab', 'arch-01', 'back again')
out = cli('member-check', 'lab', 'arch-01').stdout.strip()
assert out == 'arch-01 in lab: member', out
cli('post', 'lab', 'arch-01', 'returned')

print('arch01-member-remove-cli-ok')
