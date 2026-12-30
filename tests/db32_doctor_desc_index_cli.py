#!/usr/bin/env python3
"""db-32: doctor wiring of the DESC-index guard.

db.c declares its three indexes ascending, so
each stores its keys in listing order -- and no
guard doctor already reports looks at key
direction: the index guard reads name, unique
and columns but index_info reports no direction,
the extra-index guard matches a named index by
name alone, and the partial-index guard reads
only the partial flag. A canonical index
hand-recreated with a DESC key passed them all
while its stored key order no longer matched
the declared ascending order, and doctor called
such a database healthy with nothing naming the
cause. Doctor now reports the desc_index guard
beside the others and folds it into its exit
status:

- a CLI-created database reports desc_indexes
  all clean, desc_index_problems=0, healthy,
  exit 0;
- idx_messages_room recreated identical except
  id DESC flips doctor to unhealthy, exit
  nonzero, messages_room=wrong,
  desc_index_problems=1, while the index,
  extra_index and partial_index facets stay
  clean;
- the direction is live: index_xinfo flags the
  id key desc=1;
- doctor repairs nothing: the DESC key
  survives, a repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db32-doctor-desc-index.db'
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
cli('agent', 'db-32', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-32', 'wire desc index guard')
cli('post', 'lab', 'db-32', 'hello')

out = cli('doctor').stdout
assert ('doctor: desc_indexes messages_room=clean '
        'tasks_room=clean members_agent=clean '
        'desc_index_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added DESC key: same name, table, columns,
# uniqueness and partial flag as db.c declares,
# so every other facet stays exact and pre-db-32
# doctor read this database healthy.
con = sqlite3.connect(DB)
con.execute('DROP INDEX idx_messages_room')
con.execute(
    'CREATE INDEX idx_messages_room'
    ' ON messages(room_id,id DESC)')
con.commit()

# The direction is live: index_xinfo flags the
# id key desc=1 while room_id stays ascending.
desc = [(row[2], row[3]) for row in
        con.execute(
            'PRAGMA index_xinfo(idx_messages_room)')
        if row[5] == 1]
assert desc == [('room_id', 0), ('id', 1)], desc
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: desc_indexes messages_room=wrong '
        'tasks_room=clean members_agent=clean '
        'desc_index_problems=1') in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, r.stdout
assert 'partial_index_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: DESC key survives,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='index'"
    " AND name='idx_messages_room'").fetchone()[0]
assert 'id DESC' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db32-doctor-desc-index-cli-ok')
