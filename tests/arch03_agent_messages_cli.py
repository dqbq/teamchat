#!/usr/bin/env python3
"""arch-03: CLI agent-messages wiring of the public facade.

tc_messages_for_agent was facade-only: proven by header_test.c but
unreachable from the shipped CLI, so "what has this agent said"
needed a room-by-room `read` walk or raw SQL. This completes the
agent-centric CLI trio (agent-rooms, agent-tasks, agent-messages).
This guard seeds its own database through the CLI and pins:

- every message of the agent across all rooms prints, ascending by
  message id, with its [room#id] tag and reply marker preserved;
- other agents' messages never appear, even interleaved by id;
- a known agent with no messages is empty output with exit 0;
- an unknown agent name fails (nonzero, "no agent <name>", empty
  stdout) and creates nothing;
- missing or extra arguments fail with usage, never silently
  ignored.
"""
import os
import re
import subprocess

DB = '/tmp/arch03-agent-messages.db'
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
cli('agent', 'arch-03', 'architecture specialist')
cli('agent', 'peer', 'peer specialist')
cli('agent', 'idle', 'no messages yet')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'arch-03', 'first task')
cli('assign', 'annex', 'arch-03', 'second task')
cli('assign', 'lab', 'peer', 'peer task')
cli('post', 'lab', 'arch-03', 'hello from lab')        # #1
cli('post', 'lab', 'peer', 'peer interjection')       # #2
cli('post', 'annex', 'arch-03', 'hello from annex')   # #3
cli('post', 'lab', 'arch-03', '@1', 'reply in lab')   # #4

out = cli('agent-messages', 'arch-03').stdout
lines = out.splitlines()
assert len(lines) == 3, out
assert 'peer interjection' not in out, out
# Timestamp prefix shape matches `read`; ids/rooms ascending.
pat = re.compile(r'^[\d-]+ [\d:]+ \| '
                 r'#(\d+) \[room#(\d+)\] (>\d+ )?arch-03: (.+)$')
got = []
for line in lines:
    m = pat.match(line)
    assert m, line
    got.append((int(m.group(1)), int(m.group(2)),
                m.group(3), m.group(4)))
assert got == [(1, 1, None, 'hello from lab'),
               (3, 2, None, 'hello from annex'),
               (4, 1, '>1 ', 'reply in lab')], got

out = cli('agent-messages', 'peer').stdout
assert 'peer interjection' in out and 'hello' not in out, out

r = cli('agent-messages', 'idle')
assert r.stdout == '', r.stdout

r = cli('agent-messages', 'nobody', ok=False)
assert r.returncode != 0, r
assert 'no agent nobody' in r.stderr, r.stderr
assert r.stdout == '', r.stdout
assert 'nobody' not in cli('agents').stdout

for args in [('agent-messages',), ('agent-messages', 'arch-03', 'extra')]:
    r = cli(*args, ok=False)
    assert r.returncode != 0, r
    assert 'usage: teamchat agent-messages <agent>' in r.stderr, r.stderr
    assert r.stdout == '', r.stdout

print('arch03-agent-messages-cli-ok')
