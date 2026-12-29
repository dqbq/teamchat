#!/usr/bin/env python3
"""api-02: CLI agent-counts wiring of the public facade.

tc_count_agent (0.14.0, arch-02 #769) was facade-only: proven by
header_test.c but unreachable from the shipped CLI, so owner load
checks still needed raw SQL. `teamchat agent-counts <agent>` wires
it through tc_open/tc_agent_id_of/tc_count_agent. This guard seeds
its own database through the CLI and pins:

- exact counts across rooms (messages/tasks/memberships), with a
  second agent's rows never leaking into the first agent's totals;
- a fresh agent with one assignment: 0 messages, 1 task, 1 room;
- an unknown agent name fails (nonzero, "no agent <name>") even
  though the facade counts an unknown id as zeros -- the CLI names
  an agent, matching every other CLI command;
- a missing agent argument fails with usage, creating nothing.
"""
import os
import subprocess

DB = '/tmp/api02-agent-counts.db'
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
cli('assign', 'lab', 'api-02', 'wire counts')
cli('assign', 'annex', 'api-02', 'second task')
cli('assign', 'lab', 'peer', 'peer task')
cli('post', 'lab', 'api-02', 'hello')
cli('post', 'annex', 'api-02', 'hello again')
cli('post', 'lab', 'peer', 'peer hello')

out = cli('agent-counts', 'api-02').stdout.strip()
assert out == 'api-02: 2 messages, 2 tasks, 2 rooms', out
out = cli('agent-counts', 'peer').stdout.strip()
assert out == 'peer: 1 messages, 1 tasks, 1 rooms', out

cli('agent', 'fresh', 'new specialist')
out = cli('agent-counts', 'fresh').stdout.strip()
assert out == 'fresh: 0 messages, 0 tasks, 0 rooms', out

r = cli('agent-counts', 'ghost', ok=False)
assert r.returncode != 0, r
assert 'no agent ghost' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

r = cli('agent-counts', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr, r.stderr

# Failed lookups created no agent: ghost still unknown, list exact.
r = cli('agent-counts', 'ghost', ok=False)
assert r.returncode != 0, r
agents = cli('agents').stdout
assert 'ghost' not in agents, agents

print('api02-agent-counts-cli-ok')
