#!/usr/bin/env python3
"""db-23: doctor wiring of the generated-column guard.

db.c declares no GENERATED column, and no guard doctor
already reports looks for one -- the table guard reads
PRAGMA table_info, which omits generated/hidden columns
entirely, so a hand-added generated column on a
canonical table passed them all while SELECT * grew a
column nobody declared, and doctor called such a
database healthy with nothing naming the cause. Doctor
now reports the generated guard beside the others and
folds it into its exit status:

- a CLI-created database reports generated all clean,
  generated_problems=0, healthy, exit 0;
- messages rebuilt identical except a VIRTUAL
  body_len generated column flips doctor to unhealthy,
  exit nonzero, messages=wrong, generated_problems=1,
  while table_info still shows the canonical six
  columns and the check facet stays clean;
- doctor repairs nothing: the column survives, a
  repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db23-doctor-generated.db'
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
        assert r.returncode == 0, (args, r.returncode, r.stdout, r.stderr)
    return r


cli('init')
cli('agent', 'db-23', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-23', 'wire generated guard into doctor')
cli('post', 'lab', 'db-23', 'hello')

out = cli('doctor').stdout
assert ('doctor: generated agents=clean rooms=clean '
        'members=clean tasks=clean messages=clean '
        'generated_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added generated column: same ordinary columns,
# types, defaults, references and index as db.c
# declares, so every other facet stays exact and
# pre-db-23 doctor read this database healthy.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute(
    "CREATE TABLE messages_new(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER DEFAULT 0,"
    "body_len INTEGER GENERATED ALWAYS AS"
    " (length(body)) VIRTUAL)")
con.execute(
    'INSERT INTO messages_new(id,room_id,agent_id,body,'
    'created,reply_to) SELECT id,room_id,agent_id,body,'
    'created,reply_to FROM messages')
con.execute('DROP TABLE messages')
con.execute('ALTER TABLE messages_new RENAME TO messages')
con.execute(
    'CREATE INDEX idx_messages_room ON messages(room_id,id)')
con.commit()

# The column is live and hidden from table_info: the
# canonical six still show there, table_xinfo flags
# body_len hidden=2, and SELECT * really grew.
info = [row[1] for row in con.execute(
    'PRAGMA table_info(messages)')]
assert info == ['id', 'room_id', 'agent_id', 'body',
                'created', 'reply_to'], info
xinfo = {row[1]: row[6] for row in con.execute(
    'PRAGMA table_xinfo(messages)')}
assert xinfo['body_len'] == 2, xinfo
row = con.execute('SELECT * FROM messages').fetchone()
assert len(row) == 7 and row[6] == 5, row
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'messages=wrong generated_problems=1' in r.stdout, r.stdout
assert 'check_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: column survives, repeat agrees.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='table'"
    " AND name='messages'").fetchone()[0]
assert 'GENERATED' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db23-doctor-generated-cli-ok')
