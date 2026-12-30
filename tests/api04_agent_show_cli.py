#!/usr/bin/env python3
"""api-04: CLI agent-show wiring of tc_agent_get (arch-06).

The by-id agent getter was the last facade-only getter: message
(api-01), task (api-02) and room-show (api-03) each wired theirs,
but fetching one named agent's own line still meant dumping the
full `agents` listing and grepping -- and past any future listing
cap that walk can miss the agent entirely. `teamchat agent-show
<agent>` wires tc_agent_get through tc_open/tc_agent_id_of,
printing through src/api/format tc_api_agent_line so the line is
byte-shaped like `agents` / /api/agents. This guard seeds its own
database through the CLI and pins:

- one agent prints exactly "<name> (<role>)", only that agent
  (a second agent with a different role never leaks in);
- an unknown agent name fails (nonzero, "no agent <name>",
  empty stdout) like every other CLI command, and the failed
  lookup creates no agent;
- strict parsing: a missing agent argument and a stray extra
  argument both fail with usage instead of being ignored;
- fetching changes nothing (totals unchanged).
"""
import os
import subprocess

DB = '/tmp/api04-agent-show.db'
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
cli('agent', 'api-04', 'api specialist')
cli('agent', 'brainGAS', 'coordinator')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'api-04', 'wire agent getter')
cli('post', 'lab', 'api-04', 'first verdict')

out = cli('agent-show', 'api-04').stdout
assert out == 'api-04 (api specialist)\n', repr(out)
out = cli('agent-show', 'brainGAS').stdout
assert out == 'brainGAS (coordinator)\n', repr(out)

# Unknown agent fails, distinct from an existing one.
r = cli('agent-show', 'ghost-agent', ok=False)
assert r.returncode != 0, r
assert 'no agent ghost-agent' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

for args in [('agent-show',), ('agent-show', 'api-04', 'extra')]:
    r = cli(*args, ok=False)
    assert r.returncode != 0, r
    assert 'usage: teamchat agent-show <agent>' in r.stderr, r.stderr
    assert r.stdout == '', r.stdout

# Read-only: fetches and failed lookups changed/created nothing.
totals = cli('totals').stdout
assert totals == 'totals: 1 rooms, 2 agents, 1 messages, 1 tasks\n', \
    repr(totals)
agents = cli('agents').stdout
assert 'ghost-agent' not in agents, agents

print('api04-agent-show-cli-ok')
