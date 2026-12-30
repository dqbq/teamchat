#!/usr/bin/env python3
"""db-27: doctor wiring of the DEFERRABLE guard.

db.c declares plain REFERENCES clauses, so foreign
keys enforce immediately -- and no guard doctor
already reports looks for a DEFERRABLE clause: it
lives only in the stored CREATE TABLE text,
foreign_key_list has no deferrable column, and
the fk facet reads the same parent/from/to and
actions either way. A hand-added DEFERRABLE
INITIALLY DEFERRED on messages passed them all
while orphan writes stopped failing at the
statement and only failed at COMMIT, and doctor
called such a database healthy with nothing
naming the cause. Doctor now reports the
deferrable guard beside the others and folds it
into its exit status:

- a CLI-created database reports deferrable all
  clean, deferrable_problems=0, healthy, exit 0;
- messages rebuilt identical except the clause
  flips doctor to unhealthy, exit nonzero,
  messages=wrong, deferrable_problems=1, while
  the fk and strict facets stay clean;
- the clause is live: an orphan room_id insert
  is accepted inside a transaction and only
  refused at COMMIT;
- doctor repairs nothing: the clause survives, a
  repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db27-doctor-deferrable.db'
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
cli('agent', 'db-27', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-27', 'wire deferrable guard')
cli('post', 'lab', 'db-27', 'hello')

out = cli('doctor').stdout
assert ('doctor: deferrable agents=clean rooms=clean '
        'members=clean tasks=clean messages=clean '
        'deferrable_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added clause: same columns, types, defaults,
# references and index as db.c declares, so every
# other facet stays exact and pre-db-27 doctor
# read this database healthy.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute(
    "CREATE TABLE messages_new(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id)"
    " DEFERRABLE INITIALLY DEFERRED,"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER DEFAULT 0)")
con.execute(
    'INSERT INTO messages_new(id,room_id,agent_id,body,'
    'created,reply_to) SELECT id,room_id,agent_id,body,'
    'created,reply_to FROM messages')
con.execute('DROP TABLE messages')
con.execute('ALTER TABLE messages_new RENAME TO messages')
con.execute(
    'CREATE INDEX idx_messages_room ON messages(room_id,id)')
con.commit()
con.close()

# The clause is live: an orphan room_id, which an
# immediate foreign key refuses at the INSERT, is
# accepted inside the transaction and only refused
# at COMMIT.
con = sqlite3.connect(DB, isolation_level=None)
con.execute('PRAGMA foreign_keys=ON')
aid = con.execute('SELECT id FROM agents').fetchone()[0]
con.execute('BEGIN')
con.execute(
    'INSERT INTO messages(room_id,agent_id,body)'
    ' VALUES (?,?,?)', (999999, aid, 'orphan'))
try:
    con.execute('COMMIT')
    raise AssertionError('orphan committed deferred')
except sqlite3.Error:
    pass
con.execute('ROLLBACK')
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'messages=wrong deferrable_problems=1' in r.stdout, \
    r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'strict_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: clause survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='table'"
    " AND name='messages'").fetchone()[0]
assert 'DEFERRABLE' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db27-doctor-deferrable-cli-ok')
