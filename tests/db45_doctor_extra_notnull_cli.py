#!/usr/bin/env python3
"""db-45: doctor wiring of the
extra-notnull guard.

db.c declares NOT NULL on exactly
six columns: agents/rooms name
(unique guard) and role/topic/
task/body (notnull guard). Every
other canonical column is nullable,
table_info notnull=0 -- but no
guard doctor already reports reads
that flag on those columns: the
table guard reads name/type/pk
only, the notnull guard checks
presence on its four payload
columns only. A members table
hand-recreated with room_id
INTEGER NOT NULL REFERENCES
rooms(id) passed them all while
its schema silently tightened
under a declaration db.c never
made, and doctor called such a
database healthy with nothing
naming the cause. Doctor now
reports the extra-notnull guard
beside the others and folds it
into its exit status:

- a CLI-created database reports
  extra_notnulls all clean,
  extra_notnull_problems=0,
  healthy, exit 0;
- members rebuilt identical except
  room_id NOT NULL flips doctor to
  unhealthy, exit nonzero,
  members=wrong,
  extra_notnull_problems=1, while
  the table, fk, notnull, index,
  extra_index and pk_desc facets
  stay clean;
- the flag is live: table_info
  reports room_id notnull=1,
  agent_id notnull=0;
- doctor repairs nothing: the
  NOT NULL survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db45-doctor-extra-notnull.db'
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
cli('agent', 'db-45', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-45',
    'wire extra notnull guard')
cli('post', 'lab', 'db-45', 'hello')

out = cli('doctor').stdout
assert ('doctor: extra_notnulls agents=clean '
        'rooms=clean members=clean tasks=clean '
        'messages=clean '
        'extra_notnull_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-rebuilt members: same columns,
# references, pk slots and named
# index as db.c declares, only
# room_id carrying NOT NULL, so
# every other facet stays exact and
# pre-db-45 doctor read this
# database healthy.
con = sqlite3.connect(DB)
rows = con.execute(
    'SELECT room_id,agent_id FROM members'
).fetchall()
con.execute('DROP TABLE members')
con.execute(
    'CREATE TABLE members('
    'room_id INTEGER NOT NULL'
    ' REFERENCES rooms(id),'
    'agent_id INTEGER REFERENCES agents(id),'
    'PRIMARY KEY(room_id,agent_id))')
con.executemany(
    'INSERT INTO members(room_id,agent_id)'
    ' VALUES(?,?)', rows)
con.execute(
    'CREATE INDEX idx_members_agent'
    ' ON members(agent_id)')
con.commit()

# The flag is live: table_info
# reports room_id notnull=1 while
# agent_id stays nullable.
flags = [(row[1], row[3]) for row in con.execute(
    'PRAGMA table_info(members)')]
assert flags == [('room_id', 1),
                 ('agent_id', 0)], flags
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: extra_notnulls agents=clean '
        'rooms=clean members=wrong tasks=clean '
        'messages=clean '
        'extra_notnull_problems=1') in r.stdout, \
    r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, \
    r.stdout
assert 'pk_desc_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: NOT NULL
# survives, repeat agrees byte for
# byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master "
    "WHERE type='table'"
    " AND name='members'").fetchone()[0]
assert 'room_id INTEGER NOT NULL' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db45-doctor-extra-notnull-cli-ok')
