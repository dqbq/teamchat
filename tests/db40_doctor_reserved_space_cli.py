#!/usr/bin/env python3
"""db-40: doctor wiring of the
reserved-space guard.

Header byte 20 is the reserved
space at the end of every page,
zero in plain SQLite databases,
and no guard doctor already reports
looks at it: the pragma guard reads
the four per-connection settings
db.c applies at open, the auto-
vacuum, encoding, application-id,
page-size, default-cache-size,
schema-format and reserved-header
guards read only their own header
fields, and every schema facet
reads tables, indexes or triggers.
A database created for an extension
this binary does not load passed
them all, and doctor called it
healthy with nothing naming the
claim. Doctor now reports the
reserved-space guard beside the
others and folds it into its exit
status:

- a CLI-created database reports
  reserved_space=0,
  reserved_space_problems=0,
  healthy, exit 0;
- the same schema and rows in a file
  claiming eight reserved bytes (no
  pragma writes it, so the test
  writes the header byte at offset 20
  directly) flips doctor to
  unhealthy, exit nonzero,
  reserved_space=8,
  reserved_space_problems=1, while
  the pragma, page-size, default-
  cache-size, schema-format and
  reserved-header facets stay clean;
- the claim is live: the header byte
  at offset 20 is 8;
- doctor repairs nothing: the claim
  survives, a repeat doctor run agrees
  byte for byte.
"""
import os
import subprocess

DB = '/tmp/db40-doctor-reserved-space.db'
DBX = '/tmp/db40-doctor-reserved-space-x.db'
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


def header_reserved_space(db):
    with open(db, 'rb') as f:
        f.seek(20)
        return f.read(1)[0]


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-40', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-40',
        'wire reserved-space guard')
    cli(db, 'post', 'lab', 'db-40', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: reserved_space=0 '
        'reserved_space_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but the
# header claims reserved space, as a file
# created for an extension would: every
# other facet stays exact and pre-db-40
# doctor read this database healthy.
seed(DBX)
assert header_reserved_space(DBX) == 0, \
    header_reserved_space(DBX)
with open(DBX, 'r+b') as f:
    f.seek(20)
    f.write(bytes([8]))
assert header_reserved_space(DBX) == 8

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: reserved_space=8 '
        'reserved_space_problems=1') in r.stdout, \
    r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'page_size_problems=0' in r.stdout, r.stdout
assert ('default_cache_size_problems=0'
        in r.stdout), r.stdout
assert 'schema_format_problems=0' in r.stdout, \
    r.stdout
assert ('reserved_header_problems=0'
        in r.stdout), r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: claim survives,
# repeat agrees byte for byte.
assert header_reserved_space(DBX) == 8, \
    header_reserved_space(DBX)
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)
assert header_reserved_space(DBX) == 8, \
    header_reserved_space(DBX)

print('db40-doctor-reserved-space-cli-ok')
