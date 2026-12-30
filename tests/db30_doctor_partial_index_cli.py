#!/usr/bin/env python3
"""db-30: doctor wiring of the partial-index guard.

db.c declares its three indexes plain, with no
WHERE clause, so each holds every row -- and no
guard doctor already reports looks at
partiality: the index guard reads name, unique
and columns but never index_list's partial
column, and the extra-index guard matches a
named index by name alone. A canonical index
hand-recreated partial passed them both while
the planner silently fell back to full table
scans for the general room listing, and doctor
called such a database healthy with nothing
naming the cause. Doctor now reports the
partial_index guard beside the others and folds
it into its exit status:

- a CLI-created database reports partial_indexes
  all clean, partial_index_problems=0, healthy,
  exit 0;
- idx_messages_room recreated identical except
  WHERE id>0 flips doctor to unhealthy, exit
  nonzero, messages_room=wrong,
  partial_index_problems=1, while the index and
  extra_index facets stay clean;
- the predicate is live: the planner no longer
  uses the index for a general room lookup;
- doctor repairs nothing: the predicate
  survives, a repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db30-doctor-partial-index.db'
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
cli('agent', 'db-30', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-30', 'wire partial index guard')
cli('post', 'lab', 'db-30', 'hello')

out = cli('doctor').stdout
assert ('doctor: partial_indexes messages_room=clean '
        'tasks_room=clean members_agent=clean '
        'partial_index_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added predicate: same name, table, columns
# and uniqueness as db.c declares, so every other
# facet stays exact and pre-db-30 doctor read
# this database healthy.
con = sqlite3.connect(DB)
con.execute('DROP INDEX idx_messages_room')
con.execute(
    'CREATE INDEX idx_messages_room'
    ' ON messages(room_id,id) WHERE id>0')
con.commit()

# The predicate is live: a general room lookup
# cannot use an index that omits id<=0 rows, so
# the planner must not name it.
plan = ' '.join(
    str(row) for row in con.execute(
        'EXPLAIN QUERY PLAN SELECT id FROM messages'
        ' WHERE room_id=1 ORDER BY id'))
assert 'idx_messages_room' not in plan, plan
partial = [row[4] for row in
           con.execute('PRAGMA index_list(messages)')
           if row[1] == 'idx_messages_room']
assert partial == [1], partial
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('messages_room=wrong tasks_room=clean '
        'members_agent=clean partial_index_problems=1') in r.stdout, \
    r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: predicate survives,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='index'"
    " AND name='idx_messages_room'").fetchone()[0]
assert 'WHERE id>0' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db30-doctor-partial-index-cli-ok')
