#!/usr/bin/env python3
"""db-46: doctor wiring of the
extra-default guard.

db.c declares a DEFAULT on exactly
six columns: created x4, tasks
status, messages reply_to (default
guard). Every other canonical
column is default-free, table_info
dflt_value NULL -- but no guard
doctor already reports reads that
field on those columns: the table
guard reads name/type/pk only, the
default guard checks presence on
its six declared columns only. A
members table hand-recreated with
room_id INTEGER DEFAULT 1
REFERENCES rooms(id) passed them
all while a write omitting room_id
silently stored room 1 instead of
NULL, and doctor called such a
database healthy with nothing
naming the cause. Doctor now
reports the extra-default guard
beside the others and folds it
into its exit status:

- a CLI-created database reports
  extra_defaults all clean,
  extra_default_problems=0,
  healthy, exit 0;
- members rebuilt identical except
  room_id DEFAULT 1 flips doctor to
  unhealthy, exit nonzero,
  members=wrong,
  extra_default_problems=1, while
  the table, fk, default, index,
  extra_index and extra_notnull
  facets stay clean;
- the default is live: table_info
  reports room_id dflt_value '1',
  agent_id dflt_value NULL;
- doctor repairs nothing: the
  DEFAULT survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db46-doctor-extra-default.db'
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
cli('agent', 'db-46', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-46',
    'wire extra default guard')
cli('post', 'lab', 'db-46', 'hello')

out = cli('doctor').stdout
assert ('doctor: extra_defaults agents=clean '
        'rooms=clean members=clean tasks=clean '
        'messages=clean '
        'extra_default_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-rebuilt members: same columns,
# references, pk slots and named
# index as db.c declares, only
# room_id carrying DEFAULT 1, so
# every other facet stays exact and
# pre-db-46 doctor read this
# database healthy.
con = sqlite3.connect(DB)
rows = con.execute(
    'SELECT room_id,agent_id FROM members'
).fetchall()
con.execute('DROP TABLE members')
con.execute(
    'CREATE TABLE members('
    'room_id INTEGER DEFAULT 1'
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

# The default is live: table_info
# reports room_id dflt_value '1'
# while agent_id stays default-free.
dflts = [(row[1], row[4]) for row in con.execute(
    'PRAGMA table_info(members)')]
assert dflts == [('room_id', '1'),
                 ('agent_id', None)], dflts
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: extra_defaults agents=clean '
        'rooms=clean members=wrong tasks=clean '
        'messages=clean '
        'extra_default_problems=1') in r.stdout, \
    r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'default_problems=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, \
    r.stdout
assert 'extra_notnull_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: DEFAULT
# survives, repeat agrees byte for
# byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master "
    "WHERE type='table'"
    " AND name='members'").fetchone()[0]
assert 'room_id INTEGER DEFAULT 1' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db46-doctor-extra-default-cli-ok')
