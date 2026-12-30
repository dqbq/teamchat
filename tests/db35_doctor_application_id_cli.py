#!/usr/bin/env python3
"""db-35: doctor wiring of the application-id guard.

db.c never sets PRAGMA application_id, so a
database it creates keeps SQLite's default 0
-- and no guard doctor already reports looks
at the stamp: the pragma guard reads the four
per-connection settings db.c applies at open,
user_version is the db-02 migration slot, the
auto-vacuum/encoding guards read only their
own header fields, and every schema facet
reads tables, indexes or triggers. A file
stamped by another application passed them
all, and doctor called it healthy with
nothing naming the foreign owner. Doctor now
reports the application-id guard beside the
others and folds it into its exit status:

- a CLI-created database reports
  application_id=0, application_id_problems=0,
  healthy, exit 0;
- the same database hand-stamped
  application_id=12345 flips doctor to
  unhealthy, exit nonzero, application_id=12345,
  application_id_problems=1, while the pragma
  and index facets stay clean;
- the stamp is live: PRAGMA application_id
  reads 12345;
- doctor repairs nothing: the stamp survives,
  a repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db35-doctor-application-id.db'
DBX = '/tmp/db35-doctor-application-idx.db'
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
    cli(db, 'agent', 'db-35', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-35',
        'wire application-id guard')
    cli(db, 'post', 'lab', 'db-35', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: application_id=0 '
        'application_id_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, then a
# foreign application stamp on top: every
# other facet stays exact and pre-db-35
# doctor read this database healthy.
seed(DBX)
con = sqlite3.connect(DBX, isolation_level=None)
con.execute('PRAGMA application_id=12345')
stamp = con.execute(
    'PRAGMA application_id').fetchone()[0]
assert stamp == 12345, stamp
con.close()

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: application_id=12345 '
        'application_id_problems=1') in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: stamp survives,
# repeat agrees byte for byte.
con = sqlite3.connect(DBX)
stamp = con.execute(
    'PRAGMA application_id').fetchone()[0]
assert stamp == 12345, stamp
con.close()
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db35-doctor-application-id-cli-ok')
