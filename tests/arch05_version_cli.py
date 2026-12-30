#!/usr/bin/env python3
"""arch-05: CLI version wiring of tc_version_string.

The library version was facade-only: header_test.c proved
tc_version_string agrees with the TC_VERSION_* macros, but the
shipped CLI had no way to ask which library a deployed binary
carries -- the first question of any deploy/rollback verdict.
`teamchat version` answers from the facade before any database
open. This guard pins:

- exact output "teamchat <TC_VERSION_STRING>", derived from
  include/teamchat.h so a version bump cannot silently drift
  the CLI away from the public contract;
- no database side effect: TEAMCHAT_DB points at a fresh path
  and neither it nor its -wal/-shm siblings exist afterwards
  (asking the version must not create or migrate a database,
  and must work where the DB path is not yet usable);
- extra arguments fail with usage, never silently ignored;
- the top-level usage line names the new command.
"""
import os
import re
import subprocess

with open('include/teamchat.h') as f:
    header = f.read()
m = re.search(r'#define TC_VERSION_STRING "([^"]+)"', header)
assert m, 'TC_VERSION_STRING not found in include/teamchat.h'
expected = 'teamchat %s\n' % m.group(1)

DB = '/tmp/arch05-version.db'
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


out = cli('version').stdout
assert out == expected, (repr(out), repr(expected))

# No database was created by asking.
for suf in ('', '-wal', '-shm'):
    assert not os.path.exists(DB + suf), DB + suf

# Extra arguments are a usage error, not silently ignored.
r = cli('version', 'extra', ok=False)
assert r.returncode != 0, r
assert 'usage: teamchat version' in r.stderr, r.stderr
assert r.stdout == '', r.stdout
for suf in ('', '-wal', '-shm'):
    assert not os.path.exists(DB + suf), DB + suf

# Top-level usage names the command.
r = cli('no-such-command', ok=False)
assert r.returncode != 0, r
assert '|version' in r.stderr, r.stderr

print('arch05-version-cli-ok')
