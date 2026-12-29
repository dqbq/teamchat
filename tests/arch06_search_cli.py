#!/usr/bin/env python3
"""arch-06: CLI search wiring of tc_messages_search.

arch-08's literal substring search was facade-only: proven by
header_test.c but unreachable from the shipped CLI, so finding
one past verdict/order in a long room meant dumping `read` and
grepping by hand. `teamchat search <room> <needle...>` wires it
through tc_open/tc_room_id_of/tc_messages_search (agent-counts/
room-cursor pattern). This guard seeds its own database through
the CLI and pins:

- a hit prints in `read` line shape (created | #id agent: body),
  and only hits print -- non-matching messages in the room and
  matching messages in another room never appear;
- the needle is every remaining argument joined (multi-word);
- matching is ASCII case-insensitive, per the facade contract;
- the needle stays literal: '%' and '_' match only themselves,
  never as LIKE wildcards;
- no matches is empty output with exit 0;
- an unknown room name fails (nonzero, "no room <name>") even
  though the facade answers zero rows for an unknown id;
- a missing or empty needle fails with usage, creating nothing.
"""
import os
import re
import subprocess

DB = '/tmp/arch06-search.db'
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
cli('agent', 'arch-06', 'architecture specialist')
cli('room', 'lab', 'upgrade lab')
cli('room', 'annex', 'second room')
cli('assign', 'lab', 'arch-06', 'wire search')
cli('assign', 'annex', 'arch-06', 'second room task')

hit = posted_id(cli('post', 'lab', 'arch-06',
                    'verdict: CI GREEN on exact head').stdout)
cli('post', 'lab', 'arch-06', 'unrelated chatter')
cli('post', 'annex', 'arch-06', 'verdict: CI GREEN elsewhere')

# Multi-word needle, case-insensitive, room-isolated, read shape.
out = cli('search', 'lab', 'ci', 'green').stdout
lines = [ln for ln in out.splitlines() if ln]
assert len(lines) == 1, out
assert f'#{hit} arch-06: verdict: CI GREEN on exact head' in lines[0], lines
assert 'elsewhere' not in out and 'chatter' not in out, out

# Literal needle: '%' is not a wildcard, '_' is not any-char.
pct = posted_id(cli('post', 'lab', 'arch-06', 'coverage 100% done').stdout)
cli('post', 'lab', 'arch-06', 'coverage 1000 done')
out = cli('search', 'lab', '100%').stdout
assert f'#{pct} ' in out and '1000' not in out, out

under = posted_id(cli('post', 'lab', 'arch-06', 'token a_b here').stdout)
cli('post', 'lab', 'arch-06', 'token axb here')
out = cli('search', 'lab', 'a_b').stdout
assert f'#{under} ' in out and 'axb' not in out, out

# No matches: empty output, still success.
r = cli('search', 'lab', 'needle-that-matches-nothing')
assert r.stdout == '', r.stdout

# Unknown room fails like every other CLI command.
r = cli('search', 'ghost', 'verdict', ok=False)
assert r.returncode != 0, r
assert 'no room ghost' in r.stderr, r.stderr
assert r.stdout == '', r.stdout

# Missing / empty needle fails with usage naming the command.
r = cli('search', 'lab', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr and 'search' in r.stderr, r.stderr
r = cli('search', 'lab', '', ok=False)
assert r.returncode != 0, r
assert 'usage:' in r.stderr and 'search' in r.stderr, r.stderr

# Failed lookups created no room.
rooms = cli('rooms').stdout
assert 'ghost' not in rooms, rooms

print('arch06-search-cli-ok')
