#!/usr/bin/env python3
"""db-25: doctor wiring of the AUTOINCREMENT guard.

db.c declares every id a plain INTEGER PRIMARY KEY,
so a deleted newest row's id may be reused -- and no
guard doctor already reports looks for the keyword:
it lives only in the stored CREATE TABLE text, no
pragma lists it, the table facet reads the same
columns, types and pk either way, and the extra-table
guard explicitly excludes the sqlite_sequence the
keyword mints. A hand-added AUTOINCREMENT on
messages.id passed them all while id allocation
silently changed, and doctor called such a database
healthy with nothing naming the cause. Doctor now
reports the autoincrement guard beside the others
and folds it into its exit status:

- a CLI-created database reports autoincrement all
  clean, autoincrement_problems=0, healthy, exit 0;
- messages rebuilt identical except id INTEGER
  PRIMARY KEY AUTOINCREMENT flips doctor to
  unhealthy, exit nonzero, messages=wrong,
  autoincrement_problems=1, while the conflict and
  extra-table facets stay clean;
- the keyword is live: deleting the newest message
  and posting again does not reuse its id;
- doctor repairs nothing: the keyword survives, a
  repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db25-doctor-autoincrement.db'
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
cli('agent', 'db-25', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-25', 'wire autoincrement guard')
cli('post', 'lab', 'db-25', 'hello')

out = cli('doctor').stdout
assert ('doctor: autoincrement agents=clean rooms=clean '
        'members=clean tasks=clean messages=clean '
        'autoincrement_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added keyword: same columns, types, defaults,
# references and index as db.c declares, so every
# other facet stays exact and pre-db-25 doctor
# read this database healthy.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute(
    "CREATE TABLE messages_new(id INTEGER PRIMARY KEY"
    " AUTOINCREMENT,"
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

# The keyword is live: the newest id is not reused
# after deletion, unlike a plain INTEGER PRIMARY KEY.
mid, rid, aid = con.execute(
    'SELECT id,room_id,agent_id FROM messages').fetchone()
con.execute('DELETE FROM messages WHERE id=?', (mid,))
cur = con.execute(
    'INSERT INTO messages(room_id,agent_id,body)'
    ' VALUES (?,?,?)', (rid, aid, 'again'))
assert cur.lastrowid == mid + 1, (mid, cur.lastrowid)
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'messages=wrong autoincrement_problems=1' in r.stdout, \
    r.stdout
assert 'conflict_problems=0' in r.stdout, r.stdout
assert 'extra_table_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: keyword survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='table'"
    " AND name='messages'").fetchone()[0]
assert 'AUTOINCREMENT' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db25-doctor-autoincrement-cli-ok')
