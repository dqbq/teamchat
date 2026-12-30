#!/usr/bin/env python3
"""api-01: CLI message wiring of tc_message_get (arch-03).

The by-id message getter was facade-only as a read: `replies`
uses it only as an existence probe, so fetching one known
verdict/order by id still meant dumping `read` for its room and
grepping -- and the caller had to know the room, which the
getter does not need. `teamchat message <message-id>` wires it
through tc_open, printing through src/api/format
tc_api_message_line prefixed with the room id. This guard seeds
its own database through the CLI and pins:

- one message prints exactly, in "[room#id] #id [>reply] agent:
  body" shape, reply_to preserved, and the room is resolved
  from the id alone (a second-room message needs no room name);
- an unknown id fails (nonzero, "no message #N", empty stdout)
  instead of printing nothing with exit 0;
- junk ids (0, negative, trailing junk, non-numeric, empty) are
  refused as invalid, never silently read as a number;
- missing or extra arguments fail with usage, never silently
  ignored;
- fetching and failed lookups change nothing (totals unchanged).
"""
import os
import subprocess

DB = '/tmp/api01-message.db'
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
cli('agent', 'api-01', 'api specialist')
cli('agent', 'peer', 'peer specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'api-01', 'wire message getter')
cli('assign', 'lab', 'peer', 'answer orders')
cli('assign', 'annex', 'api-01', 'second room task')
cli('post', 'lab', 'api-01', 'owner order: report verdict')
cli('post', 'lab', 'peer', '@1', 'verdict: CI green')
cli('post', 'annex', 'api-01', 'second room note')

out = cli('message', '1').stdout
assert out == '[room#1] #1 api-01: owner order: report verdict\n', repr(out)
out = cli('message', '2').stdout
assert out == '[room#1] #2 >1 peer: verdict: CI green\n', repr(out)
out = cli('message', '3').stdout
assert out == '[room#2] #3 api-01: second room note\n', repr(out)

# Unknown id fails, distinct from an empty listing.
r = cli('message', '999999', ok=False)
assert r.returncode != 0, r
assert 'no message #999999' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

# Junk ids refused, never parsed as a nearby number.
for bad in ('0', '-3', '1junk', 'abc', ''):
    r = cli('message', bad, ok=False)
    assert r.returncode != 0, (bad, r)
    assert 'invalid message id' in r.stderr, (bad, r.stderr)
    assert r.stdout == '', (bad, r.stdout)

for args in [('message',), ('message', '1', 'extra')]:
    r = cli(*args, ok=False)
    assert r.returncode != 0, r
    assert 'usage: teamchat message <message-id>' in r.stderr, r.stderr
    assert r.stdout == '', r.stdout

# Read-only: fetches and failed lookups changed nothing.
totals = cli('totals').stdout
assert totals == 'totals: 2 rooms, 2 agents, 3 messages, 3 tasks\n', repr(totals)

print('api01-message-cli-ok')
