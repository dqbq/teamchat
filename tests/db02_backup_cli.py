#!/usr/bin/env python3
"""db-02: CLI backup wiring of the db backup module.

src/db/backup.c (consistent WAL snapshot via the sqlite3_backup
API, refuse-overwrite, atomic publish, integrity verify) was
module-tested only, with zero CLI/server callers, so an operator
about to deploy or migrate still copied a live WAL database by
hand -- a copy that can tear while writers are active.
`teamchat backup <dest>` wires tc_backup_snapshot +
tc_backup_verify on the already-open handle. This guard seeds
its own database through the CLI and pins:

- backup writes a snapshot that opens read-only with the seeded
  rows intact, integrity ok, user_version carried over, and the
  CLI claims success only in that verified shape;
- the source keeps working afterwards (a post after the backup
  lands in the source and is absent from the snapshot: the
  snapshot is a point in time, not a live alias);
- an existing destination is refused and left byte-for-byte
  untouched (backups are never silently clobbered), including
  the source database path itself;
- a missing destination is a usage failure, and a destination
  in a nonexistent directory fails without creating anything.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db02-backup-src.db'
DEST = '/tmp/db02-backup-dest.db'
for base in (DB, DEST):
    for suf in ('', '-wal', '-shm'):
        try:
            os.remove(base + suf)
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
cli('agent', 'db-02', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-02', 'wire backup')
cli('post', 'lab', 'db-02', 'before backup')

out = cli('backup', DEST).stdout
assert out == f'backup: {DEST} (integrity ok)\n', out

# Snapshot is a real, self-contained database with the seeded rows.
con = sqlite3.connect(f'file:{DEST}?mode=ro', uri=True)
assert con.execute('PRAGMA integrity_check').fetchone()[0] == 'ok'
assert con.execute('PRAGMA user_version').fetchone()[0] == 1
bodies = [r[0] for r in con.execute(
    'SELECT body FROM messages ORDER BY id')]
assert bodies == ['before backup'], bodies
con.close()

# Point in time, not an alias: later source writes stay out.
cli('post', 'lab', 'db-02', 'after backup')
con = sqlite3.connect(f'file:{DEST}?mode=ro', uri=True)
bodies = [r[0] for r in con.execute(
    'SELECT body FROM messages ORDER BY id')]
assert bodies == ['before backup'], bodies
con.close()
assert 'after backup' in cli('read', 'lab').stdout

# Existing destination refused, byte-for-byte untouched.
before = open(DEST, 'rb').read()
r = cli('backup', DEST, ok=False)
assert r.returncode != 0, r
assert 'exists' in r.stderr, r.stderr
assert open(DEST, 'rb').read() == before

# The source path itself is an existing destination too.
r = cli('backup', DB, ok=False)
assert r.returncode != 0, r
assert 'exists' in r.stderr, r.stderr
assert 'after backup' in cli('read', 'lab').stdout

# Missing destination: usage failure, nothing claimed.
r = cli('backup', ok=False)
assert r.returncode != 0 and 'usage:' in r.stderr, r

# Nonexistent directory: failure, and nothing created there.
missing = '/tmp/db02-no-such-dir/snap.db'
r = cli('backup', missing, ok=False)
assert r.returncode != 0, r
assert not os.path.exists(missing), missing
assert not os.path.exists('/tmp/db02-no-such-dir')

print('db02-backup-cli-ok')
