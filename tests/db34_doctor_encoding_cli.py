#!/usr/bin/env python3
"""db-34: doctor wiring of the encoding guard.

db.c never sets PRAGMA encoding, so a database
it creates keeps SQLite's default UTF-8 -- and
no guard doctor already reports looks at the
setting: the pragma guard reads the four
per-connection settings db.c applies at open,
the auto-vacuum guard reads only auto_vacuum,
and every schema facet reads tables, indexes
or triggers through text accessors that
transcode to UTF-8 whatever the file encoding
is. A database created as UTF-16le passed them
all, and doctor called it healthy with nothing
naming the cause. Doctor now reports the
encoding guard beside the others and folds it
into its exit status:

- a CLI-created database reports encoding=UTF-8,
  encoding_problems=0, healthy, exit 0;
- a database file created as UTF-16le before
  the CLI ever opens it flips doctor to
  unhealthy, exit nonzero, encoding=UTF-16le,
  encoding_problems=1, while the pragma and
  index facets stay clean;
- the encoding is live: PRAGMA encoding reads
  UTF-16le;
- doctor repairs nothing: the encoding
  survives, a repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db34-doctor-encoding.db'
DB16 = '/tmp/db34-doctor-encoding16.db'
for path in (DB, DB16):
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


cli(DB, 'init')
cli(DB, 'agent', 'db-34', 'database engineer')
cli(DB, 'room', 'lab', 'upgrade lab')
cli(DB, 'assign', 'lab', 'db-34', 'wire encoding guard')
cli(DB, 'post', 'lab', 'db-34', 'hello')

out = cli(DB, 'doctor').stdout
assert ('doctor: encoding=UTF-8 '
        'encoding_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-created UTF-16le file: the encoding is
# chosen before the first table exists, the seed
# table is dropped again so no extra table is
# left behind, and the CLI then creates the
# canonical schema inside the UTF-16 file. Same
# schema, rows and connection settings as db.c
# declares, so every other facet stays exact and
# pre-db-34 doctor read this database healthy.
con = sqlite3.connect(DB16, isolation_level=None)
con.execute("PRAGMA encoding='UTF-16le'")
con.execute('CREATE TABLE seed(x)')
con.execute('DROP TABLE seed')
enc = con.execute('PRAGMA encoding').fetchone()[0]
assert enc == 'UTF-16le', enc
con.close()

cli(DB16, 'init')
cli(DB16, 'agent', 'db-34', 'database engineer')
cli(DB16, 'room', 'lab', 'upgrade lab')
cli(DB16, 'assign', 'lab', 'db-34', 'wire encoding guard')
cli(DB16, 'post', 'lab', 'db-34', 'hello')

r = cli(DB16, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: encoding=UTF-16le '
        'encoding_problems=1') in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: encoding survives,
# repeat agrees byte for byte.
con = sqlite3.connect(DB16)
enc = con.execute('PRAGMA encoding').fetchone()[0]
assert enc == 'UTF-16le', enc
con.close()
r2 = cli(DB16, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db34-doctor-encoding-cli-ok')
