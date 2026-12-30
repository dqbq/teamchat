#!/usr/bin/env python3
"""db-24: doctor wiring of the ON CONFLICT guard.

db.c declares no conflict clause, so a duplicate
id is an error the caller sees -- and no guard
doctor already reports looks for one: the clause
lives only in the stored CREATE TABLE text, no
pragma lists it, and the unique/table facets read
the same columns, types and pk either way. A
hand-added ON CONFLICT REPLACE on messages.id
passed them all while a duplicate-id write
silently deleted the existing message, and doctor
called such a database healthy with nothing
naming the cause. Doctor now reports the conflict
guard beside the others and folds it into its
exit status:

- a CLI-created database reports conflict all
  clean, conflict_problems=0, healthy, exit 0;
- messages rebuilt identical except id INTEGER
  PRIMARY KEY ON CONFLICT REPLACE flips doctor to
  unhealthy, exit nonzero, messages=wrong,
  conflict_problems=1, while the check and
  generated facets stay clean;
- the clause is live: a duplicate-id insert
  replaces the stored body instead of failing;
- doctor repairs nothing: the clause survives, a
  repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db24-doctor-conflict.db'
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
cli('agent', 'db-24', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-24', 'wire conflict guard')
cli('post', 'lab', 'db-24', 'hello')

out = cli('doctor').stdout
assert ('doctor: conflict agents=clean rooms=clean '
        'members=clean tasks=clean messages=clean '
        'conflict_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added clause: same columns, types, defaults,
# references and index as db.c declares, so every
# other facet stays exact and pre-db-24 doctor
# read this database healthy.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute(
    "CREATE TABLE messages_new(id INTEGER PRIMARY KEY"
    " ON CONFLICT REPLACE,"
    "room_id INTEGER REFERENCES rooms(id),"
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

# The clause is live: a duplicate-id insert silently
# replaces the stored message instead of failing,
# and the row count does not grow.
mid, rid, aid = con.execute(
    'SELECT id,room_id,agent_id FROM messages').fetchone()
con.execute(
    'INSERT INTO messages(id,room_id,agent_id,body)'
    ' VALUES (?,?,?,?)', (mid, rid, aid, 'replaced'))
con.commit()
rows = con.execute('SELECT body FROM messages').fetchall()
assert rows == [('replaced',)], rows
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'messages=wrong conflict_problems=1' in r.stdout, \
    r.stdout
assert 'check_problems=0' in r.stdout, r.stdout
assert 'generated_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: clause survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='table'"
    " AND name='messages'").fetchone()[0]
assert 'ON CONFLICT REPLACE' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db24-doctor-conflict-cli-ok')
