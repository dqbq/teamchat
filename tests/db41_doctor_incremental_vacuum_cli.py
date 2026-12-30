#!/usr/bin/env python3
"""db-41: doctor wiring of the
incremental-vacuum guard.

Header bytes 64..67 are the
incremental-vacuum flag, nonzero
only in incremental-vacuum mode,
and no guard doctor already reports
looks at them: the auto-vacuum
guard reads PRAGMA auto_vacuum,
which SQLite derives from the
largest-root-page field at bytes
52..55, so a lone nonzero flag
still reports auto_vacuum=none; the
pragma guard reads the four
per-connection settings db.c
applies at open, the encoding,
application-id, page-size, default-
cache-size, schema-format,
reserved-header and reserved-space
guards read only their own header
fields, and every schema facet
reads tables, indexes or triggers.
A database another tool stamped in
the flag passed them all, and
doctor called it healthy with
nothing naming the claim. Doctor
now reports the incremental-vacuum
guard beside the others and folds
it into its exit status:

- a CLI-created database reports
  incremental_vacuum=0,
  incremental_vacuum_problems=0,
  healthy, exit 0;
- the same schema and rows in a file
  whose flag is stamped to one (no
  pragma writes it on its own, so
  the test writes header bytes
  64..67 directly) flips doctor to
  unhealthy, exit nonzero,
  incremental_vacuum=1,
  incremental_vacuum_problems=1,
  while the auto-vacuum, pragma,
  page-size, schema-format,
  reserved-header and reserved-space
  facets stay clean;
- the claim is live: header bytes
  64..67 read 0,0,0,1;
- doctor repairs nothing: the claim
  survives, a repeat doctor run
  agrees byte for byte.
"""
import os
import subprocess

DB = '/tmp/db41-doctor-incremental-vacuum.db'
DBX = '/tmp/db41-doctor-incremental-vacuum-x.db'
for path in (DB, DBX):
    for suf in ('', '-wal', '-shm'):
        try:
            os.remove(path + suf)
        except FileNotFoundError:
            pass


def cli(db, *args, ok=True):
    env = dict(os.environ, TEAMCHAT_DB=db)
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode,
                                   r.stdout, r.stderr)
    return r


def header_flag(db):
    with open(db, 'rb') as f:
        f.seek(64)
        return f.read(4)


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-41', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-41',
        'wire incremental-vacuum guard')
    cli(db, 'post', 'lab', 'db-41', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: incremental_vacuum=0 '
        'incremental_vacuum_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but the
# header flag claims incremental vacuum,
# as a file another tool stamped would:
# every other facet stays exact and
# pre-db-41 doctor read this database
# healthy.
seed(DBX)
assert header_flag(DBX) == bytes(4), header_flag(DBX)
with open(DBX, 'r+b') as f:
    f.seek(64)
    f.write(bytes([0, 0, 0, 1]))
assert header_flag(DBX) == bytes([0, 0, 0, 1])

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: incremental_vacuum=1 '
        'incremental_vacuum_problems=1') in r.stdout, \
    r.stdout
assert 'auto_vacuum_problems=0' in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'page_size_problems=0' in r.stdout, r.stdout
assert ('schema_format_problems=0'
        in r.stdout), r.stdout
assert ('reserved_header_problems=0'
        in r.stdout), r.stdout
assert ('reserved_space_problems=0'
        in r.stdout), r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: claim survives,
# repeat agrees byte for byte.
assert header_flag(DBX) == bytes([0, 0, 0, 1]), \
    header_flag(DBX)
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)
assert header_flag(DBX) == bytes([0, 0, 0, 1]), \
    header_flag(DBX)

print('db41-doctor-incremental-vacuum-cli-ok')
