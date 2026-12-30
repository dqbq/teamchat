#!/usr/bin/env python3
"""api-02: CLI agent-rooms wiring of tc_rooms_for_agent (arch-09).

The facade listing was proven by header_test.c but unreachable from
the shipped CLI: agent-counts says how many rooms an agent is in,
not which ones. `teamchat agent-rooms <agent>` wires it through
tc_open/tc_agent_id_of/tc_rooms_for_agent, printing through
src/api/format tc_api_room_line. This guard seeds its own database
through the CLI and pins:

- exact member rooms in room-id order, byte-shaped like `rooms`
  ("<name>: <topic> (<count> messages)"), counts included;
- a room the agent is not a member of never appears, even when it
  has messages from someone else;
- a known agent in no rooms is empty output, exit 0;
- an unknown agent name fails (nonzero, "no agent <name>") even
  though the facade answers zero rows for an unknown id -- the CLI
  names an agent, matching every other CLI command;
- a missing agent argument fails with usage, creating nothing.
"""
import os
import subprocess

DB = '/tmp/api02-agent-rooms.db'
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
cli('room', 'vault', 'peer only room')
cli('assign', 'lab', 'api-02', 'wire rooms')
cli('assign', 'annex', 'api-02', 'second task')
cli('assign', 'vault', 'peer', 'peer task')
cli('assign', 'lab', 'peer', 'peer lab task')
cli('post', 'lab', 'api-02', 'hello')
cli('post', 'lab', 'peer', 'peer hello')
cli('post', 'vault', 'peer', 'vault secret')

out = cli('agent-rooms', 'api-02').stdout
assert out == ('lab: upgrade lab (2 messages)\n'
               'annex: second room (0 messages)\n'), repr(out)
assert 'vault' not in out, out

out = cli('agent-rooms', 'peer').stdout
assert out == ('lab: upgrade lab (2 messages)\n'
               'vault: peer only room (1 messages)\n'), repr(out)

cli('agent', 'fresh', 'new specialist')
r = cli('agent-rooms', 'fresh')
assert r.stdout == '', repr(r.stdout)

r = cli('agent-rooms', 'ghost', ok=False)
assert r.returncode != 0, r
assert 'no agent ghost' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

r = cli('agent-rooms', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr, r.stderr

# Failed lookups created no agent: ghost still unknown, list exact.
r = cli('agent-rooms', 'ghost', ok=False)
assert r.returncode != 0, r
agents = cli('agents').stdout
assert 'ghost' not in agents, agents

print('api02-agent-rooms-cli-ok')
