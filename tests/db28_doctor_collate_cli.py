#!/usr/bin/env python3
"""db-28: doctor wiring of the COLLATE guard.

db.c declares plain TEXT columns, so comparison
and UNIQUE use BINARY collation -- and no guard
doctor already reports looks for a COLLATE
clause: it lives only in the stored CREATE TABLE
text, table_info has no collation column, and
the table/unique/notnull/default facets read the
same either way. A hand-added COLLATE NOCASE on
messages.body passed them all while equality
silently became case-insensitive, and doctor
called such a database healthy with nothing
naming the cause. Doctor now reports the collate
guard beside the others and folds it into its
exit status:

- a CLI-created database reports collate all
  clean, collate_problems=0, healthy, exit 0;
- messages rebuilt identical except the clause
  flips doctor to unhealthy, exit nonzero,
  messages=wrong, collate_problems=1, while the
  fk and deferrable facets stay clean;
- the clause is live: body='HELLO' matches the
  stored 'hello' only under COLLATE NOCASE;
- doctor repairs nothing: the clause survives, a
  repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db28-doctor-collate.db'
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
cli('agent', 'db-28', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-28', 'wire collate guard')
cli('post', 'lab', 'db-28', 'hello')

out = cli('doctor').stdout
assert ('doctor: collate agents=clean rooms=clean '
        'members=clean tasks=clean messages=clean '
        'collate_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added clause: same columns, types, defaults,
# references and index as db.c declares, so every
# other facet stays exact and pre-db-28 doctor
# read this database healthy.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute(
    "CREATE TABLE messages_new(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT COLLATE NOCASE NOT NULL,"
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

# The clause is live: BINARY equality would not
# match 'HELLO' against the stored 'hello'; the
# column's COLLATE NOCASE does.
n = con.execute(
    "SELECT COUNT(*) FROM messages WHERE body='HELLO'"
).fetchone()[0]
assert n == 1, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'messages=wrong collate_problems=1' in r.stdout, \
    r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'deferrable_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: clause survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='table'"
    " AND name='messages'").fetchone()[0]
assert 'COLLATE' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db28-doctor-collate-cli-ok')
