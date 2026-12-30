#!/usr/bin/env python3
"""db-44: doctor wiring of the
pk-desc guard.

db.c declares members with a plain
ascending composite PRIMARY KEY
(room_id,agent_id) -- and no guard
doctor already reports looks at
that pk autoindex's key direction:
the DESC-index guard scopes only
the three named indexes, the
unique guard reads desc only on
the agents/rooms name autoindex,
the extra-index guard consumes the
pk autoindex by key column names
alone, and the table guard reads
pk slots only. A members table
hand-recreated with PRIMARY KEY
(room_id DESC,agent_id) passed
them all while its key stored
descending under a declaration
db.c never made, and doctor called
such a database healthy with
nothing naming the cause. Doctor
now reports the pk_desc guard
beside the others and folds it
into its exit status:

- a CLI-created database reports
  pk_descs members=clean,
  pk_desc_problems=0, healthy,
  exit 0;
- members rebuilt identical except
  PRIMARY KEY(room_id DESC,
  agent_id) flips doctor to
  unhealthy, exit nonzero,
  members=wrong, pk_desc_problems=1,
  while the table, extra_index,
  desc_index, index and fk facets
  stay clean;
- the direction is live: the pk
  autoindex reports room_id desc=1,
  agent_id desc=0;
- doctor repairs nothing: the DESC
  key survives, a repeat doctor run
  agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db44-doctor-pk-desc.db'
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
    'wire pk desc guard')
cli('post', 'lab', 'db-44', 'hello')

out = cli('doctor').stdout
assert ('doctor: pk_descs members=clean '
        'pk_desc_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-rebuilt members: same columns,
# references, pk slots and named
# index as db.c declares, only the
# first key column descending, so
# every other facet stays exact and
# pre-db-44 doctor read this
# database healthy.
con = sqlite3.connect(DB)
rows = con.execute(
    'SELECT room_id,agent_id FROM members'
).fetchall()
con.execute('DROP TABLE members')
con.execute(
    'CREATE TABLE members('
    'room_id INTEGER REFERENCES rooms(id),'
    'agent_id INTEGER REFERENCES agents(id),'
    'PRIMARY KEY(room_id DESC,agent_id))')
con.executemany(
    'INSERT INTO members(room_id,agent_id)'
    ' VALUES(?,?)', rows)
con.execute(
    'CREATE INDEX idx_members_agent'
    ' ON members(agent_id)')
con.commit()

# The direction is live: the pk
# autoindex reports room_id desc=1
# while agent_id stays ascending.
pk = [row[1] for row in con.execute(
    'PRAGMA index_list(members)')
    if row[3] == 'pk']
assert len(pk) == 1, pk
desc = [(row[2], row[3]) for row in con.execute(
    'PRAGMA index_xinfo(%s)' % pk[0])
    if row[5] == 1]
assert desc == [('room_id', 1),
                ('agent_id', 0)], desc
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: pk_descs members=wrong '
        'pk_desc_problems=1') in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, \
    r.stdout
assert 'desc_index_problems=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: DESC key
# survives, repeat agrees byte for
# byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master "
    "WHERE type='table'"
    " AND name='members'").fetchone()[0]
assert 'room_id DESC' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db44-doctor-pk-desc-cli-ok')
