#!/usr/bin/env python3
"""db-07: doctor wiring of the unique guard.

src/db/unique_guard.c (db-03) was module-tested only, so
`teamchat doctor` could call a database healthy while a
pre-existing agents/rooms table lacked the name UNIQUE NOT
NULL identity db.c declares -- CREATE TABLE IF NOT EXISTS
keeps that table forever, duplicate names then land, and
lookups by name pick an arbitrary row. Doctor now reports
the guard beside the index/pragma/notnull guards and folds
it into its exit verdict. This guard seeds its own database
through the CLI and pins:

- a healthy database reports both name identities present,
  unique_problems=0, healthy, exit 0;
- a legacy rooms table rebuilt without UNIQUE on name (the
  exact shape IF NOT EXISTS would keep, NOT NULL retained)
  flips doctor to unhealthy, exit nonzero, rooms_name=wrong,
  unique_problems=1, while agents_name and the notnull/index
  guards still read clean and integrity/orphans stay zero;
- doctor repairs nothing: name is still non-unique
  afterwards and a repeat run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db07-doctor-unique.db'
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


def rooms_name_unique():
    con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
    try:
        for row in con.execute('PRAGMA index_list(rooms)'):
            if row[3] == 'u':
                return row[2]
        return 0
    finally:
        con.close()


cli('init')
cli('agent', 'db-07', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-07', 'wire unique guard into doctor')
cli('post', 'lab', 'db-07', 'hello')

out = cli('doctor').stdout
assert 'doctor: unique agents_name=present rooms_name=present ' \
       'unique_problems=0' in out, out
assert 'doctor: healthy' in out, out
assert rooms_name_unique() == 1

# Legacy non-unique name: rebuild rooms exactly as db.c
# declares it except name loses UNIQUE, preserving the row.
# legacy_alter_table keeps child FK references naming "rooms"
# instead of following the rename to rooms_old.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute('PRAGMA legacy_alter_table=ON')
con.execute('ALTER TABLE rooms RENAME TO rooms_old')
con.execute('CREATE TABLE rooms(id INTEGER PRIMARY KEY,'
            'name TEXT NOT NULL,topic TEXT NOT NULL,'
            'created TEXT DEFAULT CURRENT_TIMESTAMP)')
con.execute('INSERT INTO rooms SELECT * FROM rooms_old')
con.execute('DROP TABLE rooms_old')
con.commit()
con.close()
assert rooms_name_unique() == 0

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'agents_name=present' in r.stdout, r.stdout
assert 'rooms_name=wrong' in r.stdout, r.stdout
assert 'unique_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the identity verdict flips; data itself is sound.
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout

# Doctor repairs nothing: still non-unique, repeat agrees.
assert rooms_name_unique() == 0
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db07-doctor-unique-cli-ok')
