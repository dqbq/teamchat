#!/usr/bin/env python3
"""api-01: CLI replies wiring of tc_replies_to_message.

arch-09's direct-replies listing was facade-only: proven by
header_test.c but unreachable from the shipped CLI, so "who
answered this order/verdict" meant dumping `read` and grepping
reply_to by hand (arch-06 #983 named the gap).
`teamchat replies <message-id>` wires it through
tc_open/tc_message_get/tc_replies_to_message (search pattern).
This guard seeds its own database through the CLI and pins:

- direct replies print in `read` line shape (created | #id
  >parent agent: body), ascending by id, and only direct
  replies -- a reply to a reply, a reply to another parent,
  unrelated posts, and a cross-room reply attempt (neutralised
  to unthreaded by reply integrity) never appear;
- asking for the reply's own replies shows the grandchild, so
  depth is the caller's explicit walk, not a recursive dump;
- a real message with no replies is empty output, exit 0;
- an unknown id fails (nonzero, "no message #N") instead of
  masquerading as zero replies, even though the facade answers
  zero rows for an absent id;
- junk ids (0, negative, trailing junk, non-numeric, empty) are
  refused as invalid, never silently read as a number;
- a missing id fails with usage naming the command.
"""
import os
import re
import subprocess

DB = '/tmp/api01-replies.db'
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


def posted_id(out):
    m = re.search(r'#(\d+)', out)
    assert m, out
    return int(m.group(1))


cli('init')
cli('agent', 'api-01', 'api specialist')
cli('agent', 'peer-01', 'peer engineer')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'api-01', 'wire replies')
cli('assign', 'lab', 'peer-01', 'answer orders')
cli('assign', 'annex', 'api-01', 'second room task')

parent = posted_id(cli('post', 'lab', 'api-01',
                       'owner order: report verdict').stdout)
reply1 = posted_id(cli('post', 'lab', 'peer-01', f'@{parent}',
                       'verdict: CI green').stdout)
reply2 = posted_id(cli('post', 'lab', 'api-01', f'@{parent}',
                       'verdict: limits named').stdout)
grandchild = posted_id(cli('post', 'lab', 'peer-01', f'@{reply1}',
                           'follow-up on the green verdict').stdout)
other = posted_id(cli('post', 'lab', 'api-01',
                      'unrelated parent').stdout)
cli('post', 'lab', 'peer-01', f'@{other}', 'reply elsewhere')
cli('post', 'lab', 'api-01', 'plain chatter, no parent')
# Cross-room reply attempt: integrity neutralises it to an
# unthreaded annex post, so it must not answer the lab parent.
cli('post', 'annex', 'api-01', f'@{parent}', 'cross-room attempt')

# Direct replies only, read shape, ascending, nothing else.
out = cli('replies', str(parent)).stdout
lines = [ln for ln in out.splitlines() if ln]
assert len(lines) == 2, out
assert f'#{reply1} >{parent} peer-01: verdict: CI green' in lines[0], lines
assert f'#{reply2} >{parent} api-01: verdict: limits named' in lines[1], lines
for absent in ('follow-up', 'reply elsewhere', 'plain chatter',
               'cross-room'):
    assert absent not in out, (absent, out)

# Depth is explicit: the grandchild answers reply1, not parent.
out = cli('replies', str(reply1)).stdout
lines = [ln for ln in out.splitlines() if ln]
assert len(lines) == 1, out
assert f'#{grandchild} >{reply1} peer-01: follow-up' in lines[0], lines

# Real message, no replies: empty output, still success.
r = cli('replies', str(grandchild))
assert r.stdout == '', r.stdout

# Unknown id fails, distinct from zero replies.
r = cli('replies', '999999', ok=False)
assert r.returncode != 0, r
assert 'no message #999999' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

# Junk ids refused, never parsed as a nearby number.
for bad in ('0', '-3', f'{parent}junk', 'abc', ''):
    r = cli('replies', bad, ok=False)
    assert r.returncode != 0, (bad, r)
    assert 'invalid message id' in r.stderr, (bad, r.stderr)
    assert r.stdout == '', (bad, r.stdout)

# Missing id fails with usage naming the command.
r = cli('replies', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr and 'replies' in r.stderr, r.stderr

print('api01-replies-cli-ok')
