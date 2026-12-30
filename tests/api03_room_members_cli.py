#!/usr/bin/env python3
"""api-03: CLI room-members wiring of tc_members_in_room (arch-04).

The facade listing was proven by header_test.c but unreachable from
the shipped CLI: room-counts says how many members a room has and
member-check answers for one named agent, but who is assigned to
an isolated room still needed raw SQL. `teamchat room-members
<room>` wires it through tc_open/tc_room_id_of/tc_members_in_room,
printing through src/api/format tc_api_agent_line. This guard
seeds its own database through the CLI and pins:

- exact members in agent-id order, byte-shaped like `agents`
  ("<name> (<role>)");
- an agent assigned only to another room, and an agent in no
  room at all, never appear;
- an existing room with no members is empty output, exit 0;
- an unknown room name fails (nonzero, "no room <name>", empty
  stdout) even though the facade answers zero rows for an unknown
  id -- the CLI names a room, matching every other CLI command;
- strict parsing: a missing room argument and a stray extra
  argument both fail with usage instead of being ignored;
- the listing is live membership, not the agent registry: after
  member-remove the agent leaves this room's list but stays in
  the other room it belongs to;
- failed lookups create no room.
"""
import os
import subprocess

DB = '/tmp/api03-room-members.db'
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
cli('agent', 'peer', 'peer specialist')
cli('agent', 'outsider', 'unassigned specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('room', 'empty', 'no members yet')
cli('assign', 'lab', 'api-03', 'wire members')
cli('assign', 'lab', 'peer', 'peer lab task')
cli('assign', 'annex', 'peer', 'peer annex task')

out = cli('room-members', 'lab').stdout
assert out == ('api-03 (api specialist)\n'
               'peer (peer specialist)\n'), repr(out)
assert 'outsider' not in out, out

out = cli('room-members', 'annex').stdout
assert out == 'peer (peer specialist)\n', repr(out)

r = cli('room-members', 'empty')
assert r.stdout == '', repr(r.stdout)

r = cli('room-members', 'ghost-room', ok=False)
assert r.returncode != 0, r
assert 'no room ghost-room' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

r = cli('room-members', ok=False)
assert r.returncode != 0, r
assert 'usage: teamchat room-members <room>' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

r = cli('room-members', 'lab', 'extra', ok=False)
assert r.returncode != 0, r
assert 'usage: teamchat room-members <room>' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

# Live membership: removal leaves this room's list only.
cli('member-remove', 'lab', 'peer')
out = cli('room-members', 'lab').stdout
assert out == 'api-03 (api specialist)\n', repr(out)
out = cli('room-members', 'annex').stdout
assert out == 'peer (peer specialist)\n', repr(out)

# Failed lookups created no room: ghost-room still unknown.
r = cli('room-members', 'ghost-room', ok=False)
assert r.returncode != 0, r
rooms = cli('rooms').stdout
assert 'ghost-room' not in rooms, rooms

print('api03-room-members-cli-ok')
