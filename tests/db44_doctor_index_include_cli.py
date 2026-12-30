#!/usr/bin/env python3
"""db-44: doctor wiring of the
index-include guard.

db.c declares its three indexes
with no INCLUDE clause, so each
stores only its key columns plus
the rowid -- and no guard doctor
already reports looks at included
payload columns: the index guard
reads name, unique and key
columns but index_info lists key
columns only, the extra-index
guard matches a named index by
name alone, the partial-index
guard reads only the partial
flag, and the DESC-index and
index-collate guards skip non-key
index_xinfo rows outright. A
canonical index hand-recreated
with INCLUDE(body) passed them
all while every message body was
duplicated into an index db.c
declared key-only, and doctor
called such a database healthy
with nothing naming the cause.
Doctor now reports the
index_include guard beside the
others and folds it into its exit
status:

- a CLI-created database reports
  index_includes all clean,
  index_include_problems=0,
  healthy, exit 0;
- idx_messages_room recreated
  identical except INCLUDE(body)
  flips doctor to unhealthy, exit
  nonzero, messages_room=wrong,
  index_include_problems=1, while
  the index, extra_index,
  partial_index, desc_index and
  index_collate facets stay clean;
- the payload is live:
  index_xinfo lists body as a
  non-key row with a real cid,
  beside the room_id/id keys;
- doctor repairs nothing: the
  INCLUDE clause survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db44-doctor-index-include.db'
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
cli('agent', 'db-44', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-44',
    'wire index include guard')
cli('post', 'lab', 'db-44', 'hello')

out = cli('doctor').stdout
assert ('doctor: index_includes '
        'messages_room=clean '
        'tasks_room=clean '
        'members_agent=clean '
        'index_include_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added INCLUDE payload: same
# name, table, key columns,
# uniqueness, partial flag,
# direction and key collation as
# db.c declares, so every other
# facet stays exact and pre-db-44
# doctor read this database
# healthy.
con = sqlite3.connect(DB)
con.execute('DROP INDEX idx_messages_room')
con.execute(
    'CREATE INDEX idx_messages_room'
    ' ON messages(room_id,id) INCLUDE(body)')
con.commit()

# The payload is live: index_xinfo
# lists body as a non-key row with
# a real column id, while the keys
# stay room_id/id.
rows = [(row[2], row[5]) for row in
        con.execute(
            'PRAGMA index_xinfo(idx_messages_room)')
        if row[1] >= 0]
assert rows == [('room_id', 1), ('id', 1),
                ('body', 0)], rows
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: index_includes '
        'messages_room=wrong '
        'tasks_room=clean '
        'members_agent=clean '
        'index_include_problems=1') in r.stdout, \
    r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, \
    r.stdout
assert 'partial_index_problems=0' in r.stdout, \
    r.stdout
assert 'desc_index_problems=0' in r.stdout, r.stdout
assert 'index_collate_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: INCLUDE
# clause survives, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master "
    "WHERE type='index'"
    " AND name='idx_messages_room'").fetchone()[0]
assert 'INCLUDE(body)' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db44-doctor-index-include-cli-ok')
