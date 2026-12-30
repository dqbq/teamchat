#!/usr/bin/env python3
"""db-10: doctor wiring of the table guard.

src/db/table_guard.c (db-01) was module-tested only, so
`teamchat
doctor` could call a database healthy while a pre-existing
table carried wrong/extra/missing columns, wrong declared
types, or a wrong primary key: CREATE TABLE IF NOT EXISTS
in db.c keeps that table forever, and the guards doctor
already reports each check one facet (indexes, pragmas,
NOT NULL, name UNIQUE, REFERENCES), none of which names a
column-shape drift. Doctor now reports the guard beside
them and folds it into its exit verdict. This guard seeds
its own database through the CLI and pins:

- a healthy database reports all five tables present,
  table_problems=0, healthy, exit 0;
- an extra column on rooms (the exact drift IF NOT EXISTS
  would keep, every other facet untouched) flips doctor to
  unhealthy, exit nonzero, rooms=wrong, table_problems=1,
  while the other four tables still read present and
  integrity/orphans/index/pragma/notnull/unique/fk all
  stay zero -- only the table verdict flips;
- doctor repairs nothing: the extra column and its row
  survive afterwards and a repeat run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db10-doctor-table.db'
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


def rooms_columns():
    con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
    try:
        return [row[1] for row in
                con.execute('PRAGMA table_info(rooms)')]
    finally:
        con.close()


cli('init')
cli('agent', 'db-10', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-10', 'wire table guard into doctor')
cli('post', 'lab', 'db-10', 'hello')

out = cli('doctor').stdout
assert 'doctor: tables agents=present rooms=present ' \
       'members=present tasks=present messages=present ' \
       'table_problems=0' in out, out
assert 'doctor: healthy' in out, out
assert rooms_columns() == ['id', 'name', 'topic', 'created']

# Column-shape drift: an extra column db.c never declares.
# Every other guard facet (unique name, NOT NULL topic,
# indexes, references) is untouched, so pre-db-10 doctor
# called this healthy.
con = sqlite3.connect(DB)
con.execute('ALTER TABLE rooms ADD COLUMN note TEXT')
con.execute("UPDATE rooms SET note='drift' WHERE name='lab'")
con.commit()
con.close()
assert rooms_columns() == ['id', 'name', 'topic', 'created', 'note']

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'agents=present' in r.stdout, r.stdout
assert 'rooms=wrong' in r.stdout, r.stdout
assert 'members=present' in r.stdout, r.stdout
assert 'tasks=present' in r.stdout, r.stdout
assert 'messages=present' in r.stdout, r.stdout
assert 'table_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the table verdict flips; data and facets are sound.
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout

# Doctor repairs nothing: extra column + row survive, repeat agrees.
assert rooms_columns() == ['id', 'name', 'topic', 'created', 'note']
con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    assert con.execute(
        "SELECT note FROM rooms WHERE name='lab'"
    ).fetchone() == ('drift',)
finally:
    con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db10-doctor-table-cli-ok')
