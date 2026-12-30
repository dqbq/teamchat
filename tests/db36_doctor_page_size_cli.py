#!/usr/bin/env python3
"""db-36: doctor wiring of the page-size guard.

db.c never sets PRAGMA page_size, so a
database it creates keeps SQLite's default
4096 -- and no guard doctor already reports
looks at the layout: the pragma guard reads
the four per-connection settings db.c
applies at open, the auto-vacuum, encoding
and application-id guards read only their
own header fields, and every schema facet
reads tables, indexes or triggers. A file
created with another page size passed them
all, and doctor called it healthy with
nothing naming the foreign layout. Doctor
now reports the page-size guard beside the
others and folds it into its exit status:

- a CLI-created database reports
  page_size=4096, page_size_problems=0,
  healthy, exit 0;
- the same schema and rows created in a
  file whose page_size was set to 1024
  before the first table flips doctor to
  unhealthy, exit nonzero, page_size=1024,
  page_size_problems=1, while the pragma
  and index facets stay clean;
- the layout is live: PRAGMA page_size
  reads 1024;
- doctor repairs nothing: the page size
  survives, a repeat doctor run agrees
  byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db36-doctor-page-size.db'
DBX = '/tmp/db36-doctor-page-size-idx.db'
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


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-36', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-36',
        'wire page-size guard')
    cli(db, 'post', 'lab', 'db-36', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: page_size=4096 '
        'page_size_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but the
# file was created at page_size 1024 before
# its first table: every other facet stays
# exact and pre-db-36 doctor read this
# database healthy.
con = sqlite3.connect(DBX, isolation_level=None)
con.execute('PRAGMA page_size=1024')
con.execute('CREATE TABLE tc_db36_seed(x)')
con.execute('DROP TABLE tc_db36_seed')
size = con.execute(
    'PRAGMA page_size').fetchone()[0]
assert size == 1024, size
con.close()
seed(DBX)

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: page_size=1024 '
        'page_size_problems=1') in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: page size
# survives, repeat agrees byte for byte.
con = sqlite3.connect(DBX)
size = con.execute(
    'PRAGMA page_size').fetchone()[0]
assert size == 1024, size
con.close()
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db36-doctor-page-size-cli-ok')
