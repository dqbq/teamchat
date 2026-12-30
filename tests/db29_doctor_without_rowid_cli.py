#!/usr/bin/env python3
"""db-29: doctor wiring of the WITHOUT ROWID guard.

db.c declares ordinary rowid tables, so INTEGER
PRIMARY KEY is the rowid alias and ids
auto-assign -- and no guard doctor already
reports looks at storage class: the option lives
only in the stored CREATE TABLE text, table_info
has no rowid-ness column, and the table/unique/
notnull/default facets read the same either way.
A hand-rebuilt messages table declared WITHOUT
ROWID passed them all while the rowid vanished
and NULL-id inserts stopped auto-assigning, and
doctor called such a database healthy with
nothing naming the cause. Doctor now reports the
without_rowid guard beside the others and folds
it into its exit status:

- a CLI-created database reports without_rowid
  all clean, without_rowid_problems=0, healthy,
  exit 0;
- messages rebuilt identical except the option
  flips doctor to unhealthy, exit nonzero,
  messages=wrong, without_rowid_problems=1,
  while the fk and collate facets stay clean;
- the option is live: SELECT rowid fails on the
  rebuilt table, where db.c's table answers it;
- doctor repairs nothing: the option survives, a
  repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db29-doctor-without-rowid.db'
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
cli('agent', 'db-29', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-29', 'wire without rowid guard')
cli('post', 'lab', 'db-29', 'hello')

out = cli('doctor').stdout
assert ('doctor: without_rowid agents=clean rooms=clean '
        'members=clean tasks=clean messages=clean '
        'without_rowid_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added option: same columns, types, defaults,
# references and index as db.c declares, so every
# other facet stays exact and pre-db-29 doctor
# read this database healthy.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute(
    "CREATE TABLE messages_new(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER DEFAULT 0) WITHOUT ROWID")
con.execute(
    'INSERT INTO messages_new(id,room_id,agent_id,body,'
    'created,reply_to) SELECT id,room_id,agent_id,body,'
    'created,reply_to FROM messages')
con.execute('DROP TABLE messages')
con.execute('ALTER TABLE messages_new RENAME TO messages')
con.execute(
    'CREATE INDEX idx_messages_room ON messages(room_id,id)')
con.commit()

# The option is live: db.c's rowid table answers
# SELECT rowid; a WITHOUT ROWID table has none.
try:
    con.execute('SELECT rowid FROM messages').fetchall()
    raise AssertionError('rowid unexpectedly present')
except sqlite3.OperationalError:
    pass
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'messages=wrong without_rowid_problems=1' in r.stdout, \
    r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'collate_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: option survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='table'"
    " AND name='messages'").fetchone()[0]
assert 'WITHOUT ROWID' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db29-doctor-without-rowid-cli-ok')
