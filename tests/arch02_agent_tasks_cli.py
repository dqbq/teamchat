#!/usr/bin/env python3
"""arch-02: CLI agent-tasks wiring of the public facade.

tc_tasks_for_agent was facade-only: proven by header_test.c but
unreachable from the shipped CLI, so "what does this agent carry"
needed a room-by-room `tasks` walk or raw SQL.
`teamchat agent-tasks <agent>` wires it through
tc_open/tc_agent_id_of, in the agent-rooms pattern, with api-03
room-members strict one-argument parsing. This guard seeds its own
database through the CLI and pins:

- every task of the agent across all rooms prints, ascending by
  task id (assignment order across rooms), in the
  "agent [room#id] [status] [task#id] task" shape;
- other agents' tasks never appear, even interleaved by task id;
- a status change through task-status is reflected on re-listing;
- a known agent with no tasks is empty output with exit 0;
- an unknown agent name fails (nonzero, "no agent <name>", empty
  stdout) and creates nothing, even though the facade answers
  TC_OK with zero rows for an absent agent id;
- missing or extra arguments fail with usage, never silently
  ignored.
"""
import os
import subprocess

DB = '/tmp/arch02-agent-tasks.db'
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
cli('agent', 'arch-02', 'architecture specialist')
cli('agent', 'peer', 'peer specialist')
cli('agent', 'idle', 'no tasks yet')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'arch-02', 'first task')
cli('assign', 'annex', 'peer', 'peer task')
cli('assign', 'annex', 'arch-02', 'second task')

out = cli('agent-tasks', 'arch-02').stdout
assert out == ('arch-02 [room#1] [assigned] [task#1] first task\n'
               'arch-02 [room#2] [assigned] [task#3] second task\n'), out
assert 'peer task' not in out, out

out = cli('agent-tasks', 'peer').stdout
assert out == 'peer [room#2] [assigned] [task#2] peer task\n', out

cli('task-status', '3', 'working')
out = cli('agent-tasks', 'arch-02').stdout
assert '[working] [task#3] second task' in out, out
assert '[assigned] [task#1] first task' in out, out

r = cli('agent-tasks', 'idle')
assert r.stdout == '', r.stdout

# Unknown agent fails and creates nothing.
r = cli('agent-tasks', 'nobody', ok=False)
assert r.returncode != 0, r
assert 'no agent nobody' in r.stderr, r.stderr
assert r.stdout == '', r.stdout
agents = cli('agents').stdout
assert 'nobody' not in agents, agents

for args in [('agent-tasks',), ('agent-tasks', 'arch-02', 'extra')]:
    r = cli(*args, ok=False)
    assert r.returncode != 0, r
    assert 'usage: teamchat agent-tasks <agent>' in r.stderr, r.stderr
    assert r.stdout == '', r.stdout

print('arch02-agent-tasks-cli-ok')
