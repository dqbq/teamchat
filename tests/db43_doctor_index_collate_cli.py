#!/usr/bin/env python3
"""db-43: doctor wiring of the
index-collate guard.

db.c declares its three indexes
with no COLLATE clause, so every
key compares BINARY -- and no
guard doctor already reports looks
at key collation: the index guard
reads name, unique and columns but
index_info reports no collation,
the extra-index guard matches a
named index by name alone, the
partial-index guard reads only the
partial flag, the DESC-index guard
reads only the desc flag, and the
collate guard scans only the
stored CREATE TABLE text, which an
index-level COLLATE never enters.
A canonical index hand-recreated
with a COLLATE NOCASE key passed
them all while its keys compared
under a sequence db.c never
declared, and doctor called such
a database healthy with nothing
naming the cause. Doctor now
reports the index_collate guard
beside the others and folds it
into its exit status:

- a CLI-created database reports
  index_collates all clean,
  index_collate_problems=0,
  healthy, exit 0;
- idx_messages_room recreated
  identical except room_id COLLATE
  NOCASE flips doctor to
  unhealthy, exit nonzero,
  messages_room=wrong,
  index_collate_problems=1, while
  the index, extra_index,
  partial_index, desc_index and
  (table) collate facets stay
  clean;
- the collation is live:
  index_xinfo reports the room_id
  key coll=NOCASE, id BINARY;
- doctor repairs nothing: the
  COLLATE key survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db43-doctor-index-collate.db'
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
cli('agent', 'db-43', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-43',
    'wire index collate guard')
cli('post', 'lab', 'db-43', 'hello')

out = cli('doctor').stdout
assert ('doctor: index_collates '
        'messages_room=clean '
        'tasks_room=clean '
        'members_agent=clean '
        'index_collate_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added COLLATE key: same
# name, table, columns, uniqueness,
# partial flag and direction as
# db.c declares, so every other
# facet stays exact and pre-db-43
# doctor read this database
# healthy.
con = sqlite3.connect(DB)
con.execute('DROP INDEX idx_messages_room')
con.execute(
    'CREATE INDEX idx_messages_room'
    ' ON messages(room_id COLLATE NOCASE,id)')
con.commit()

# The collation is live:
# index_xinfo reports room_id
# NOCASE while id stays BINARY.
coll = [(row[2], row[4]) for row in
        con.execute(
            'PRAGMA index_xinfo(idx_messages_room)')
        if row[5] == 1]
assert coll == [('room_id', 'NOCASE'),
                ('id', 'BINARY')], coll
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: index_collates '
        'messages_room=wrong '
        'tasks_room=clean '
        'members_agent=clean '
        'index_collate_problems=1') in r.stdout, \
    r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, \
    r.stdout
assert 'partial_index_problems=0' in r.stdout, \
    r.stdout
assert 'desc_index_problems=0' in r.stdout, \
    r.stdout
assert 'collate_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: COLLATE
# key survives, repeat agrees byte
# for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master "
    "WHERE type='index'"
    " AND name='idx_messages_room'").fetchone()[0]
assert 'COLLATE NOCASE' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db43-doctor-index-collate-cli-ok')
