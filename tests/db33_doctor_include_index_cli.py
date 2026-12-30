#!/usr/bin/env python3
"""db-33: doctor wiring of the INCLUDE-index guard.

db.c declares its three indexes key-only, so each
stores only its key columns plus the rowid -- and
no guard doctor already reports looks at included
columns: the index guard reads name, unique and
key columns but index_info hides payloads, the
extra-index guard matches a named index by name
alone, the partial-index guard reads only the
partial flag, and the DESC-index guard skips
non-key rows. A canonical index hand-recreated
with INCLUDE(body) passed them all while every
entry duplicated the payload, and doctor called
such a database healthy with nothing naming the
cause. Doctor now reports the include_index guard
beside the others and folds it into its exit
status:

- a CLI-created database reports include_indexes
  all clean, include_index_problems=0, healthy,
  exit 0;
- idx_messages_room recreated identical except
  INCLUDE(body) flips doctor to unhealthy, exit
  nonzero, messages_room=wrong,
  include_index_problems=1, while the index,
  extra_index, partial_index and desc_index
  facets stay clean;
- the payload is live: index_xinfo shows body as
  a non-key row with a real column id;
- doctor repairs nothing: the INCLUDE clause
  survives, a repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db33-doctor-include-index.db'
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
cli('assign', 'lab', 'db-33', 'wire include index guard')
cli('post', 'lab', 'db-33', 'hello')

out = cli('doctor').stdout
assert ('doctor: include_indexes messages_room=clean '
        'tasks_room=clean members_agent=clean '
        'include_index_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added INCLUDE payload: same name, table, key
# columns, uniqueness, partial flag and direction
# as db.c declares, so every other facet stays
# exact and pre-db-33 doctor read this healthy.
con = sqlite3.connect(DB)
con.execute('DROP INDEX idx_messages_room')
con.execute(
    'CREATE INDEX idx_messages_room'
    ' ON messages(room_id,id) INCLUDE(body)')
con.commit()

# The payload is live: index_xinfo lists body as a
# non-key row (key=0) with cid>=0, unlike the
# rowid tail (cid=-1).
rows = [(row[1], row[2], row[5]) for row in
        con.execute(
            'PRAGMA index_xinfo(idx_messages_room)')]
assert (3, 'body', 0) in rows, rows
assert all(cid < 0 for cid, _name, key in rows
           if key == 0 and _name != 'body'), rows
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: include_indexes messages_room=wrong '
        'tasks_room=clean members_agent=clean '
        'include_index_problems=1') in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, r.stdout
assert 'partial_index_problems=0' in r.stdout, r.stdout
assert 'desc_index_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: INCLUDE survives,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='index'"
    " AND name='idx_messages_room'").fetchone()[0]
assert 'INCLUDE(body)' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db33-doctor-include-index-cli-ok')
