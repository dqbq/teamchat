#!/usr/bin/env python3
"""db-33: doctor wiring of the auto-vacuum guard.

db.c never sets PRAGMA auto_vacuum, so a database
it creates keeps SQLite's default NONE -- and no
guard doctor already reports looks at the setting:
the pragma guard reads the four per-connection
settings db.c applies at open, and every schema
facet reads tables, indexes or triggers, none of
which auto-vacuum disturbs. A database
hand-converted to INCREMENTAL (pointer-map pages
on every write, periodic incremental_vacuum calls
nothing here ever makes) passed them all, and
doctor called it healthy with nothing naming the
cause. Doctor now reports the auto_vacuum guard
beside the others and folds it into its exit
status:

- a CLI-created database reports auto_vacuum=none,
  auto_vacuum_problems=0, healthy, exit 0;
- the same database converted with PRAGMA
  auto_vacuum=INCREMENTAL + VACUUM flips doctor
  to unhealthy, exit nonzero,
  auto_vacuum=incremental,
  auto_vacuum_problems=1, while the pragma and
  index facets stay clean;
- the mode is live: PRAGMA auto_vacuum reads 2;
- doctor repairs nothing: the mode survives, a
  repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db33-doctor-auto-vacuum.db'
for suf in ('', '-wal', '-shm'):
    try:
        os.remove(DB + suf)
    except FileNotFoundError:
        pass


def cli(*args, ok=True):
    env = dict(os.environ, TEAMCHAT_DB=DB)
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode,
                                   r.stdout, r.stderr)
    return r


cli('init')
cli('agent', 'db-33', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-33', 'wire auto vacuum guard')
cli('post', 'lab', 'db-33', 'hello')

out = cli('doctor').stdout
assert ('doctor: auto_vacuum=none '
        'auto_vacuum_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-converted storage mode: same schema, rows
# and connection settings as db.c declares, so
# every other facet stays exact and pre-db-33
# doctor read this database healthy.
con = sqlite3.connect(DB, isolation_level=None)
con.execute('PRAGMA auto_vacuum=INCREMENTAL')
con.execute('VACUUM')
mode = con.execute('PRAGMA auto_vacuum').fetchone()[0]
assert mode == 2, mode
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: auto_vacuum=incremental '
        'auto_vacuum_problems=1') in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: mode survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
mode = con.execute('PRAGMA auto_vacuum').fetchone()[0]
assert mode == 2, mode
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db33-doctor-auto-vacuum-cli-ok')
