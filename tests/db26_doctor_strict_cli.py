#!/usr/bin/env python3
"""db-26: doctor wiring of the STRICT guard.

db.c declares no STRICT table option, so ordinary
type affinity applies -- and no guard doctor already
reports looks for the option: it lives only in the
stored CREATE TABLE text, no pragma lists it, the
table facet reads the same columns, types and pk
either way, and every canonical column type is a
legal STRICT type. A hand-added STRICT on messages
passed them all while writes db.c accepts started
failing for their type alone, and doctor called such
a database healthy with nothing naming the cause.
Doctor now reports the strict guard beside the
others and folds it into its exit status:

- a CLI-created database reports strict all clean,
  strict_problems=0, healthy, exit 0;
- messages rebuilt identical except the STRICT
  option flips doctor to unhealthy, exit nonzero,
  messages=wrong, strict_problems=1, while the
  autoincrement and conflict facets stay clean;
- the option is live: non-numeric text into the
  INTEGER reply_to is refused, where affinity
  would have stored it;
- doctor repairs nothing: the option survives, a
  repeat doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db26-doctor-strict.db'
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
cli('agent', 'db-26', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-26', 'wire strict guard')
cli('post', 'lab', 'db-26', 'hello')

out = cli('doctor').stdout
assert ('doctor: strict agents=clean rooms=clean '
        'members=clean tasks=clean messages=clean '
        'strict_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added option: same columns, types, defaults,
# references and index as db.c declares, so every
# other facet stays exact and pre-db-26 doctor
# read this database healthy.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute(
    "CREATE TABLE messages_new(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER DEFAULT 0) STRICT")
con.execute(
    'INSERT INTO messages_new(id,room_id,agent_id,body,'
    'created,reply_to) SELECT id,room_id,agent_id,body,'
    'created,reply_to FROM messages')
con.execute('DROP TABLE messages')
con.execute('ALTER TABLE messages_new RENAME TO messages')
con.execute(
    'CREATE INDEX idx_messages_room ON messages(room_id,id)')
con.commit()

# The option is live: non-numeric text reply_to,
# which type affinity would store as-is in an
# INTEGER column, is refused.
rid, aid = con.execute(
    'SELECT room_id,agent_id FROM messages').fetchone()
try:
    con.execute(
        'INSERT INTO messages(room_id,agent_id,body,'
        'reply_to) VALUES (?,?,?,?)',
        (rid, aid, 'again', 'not-a-number'))
    raise AssertionError('text reply_to stored STRICT')
except sqlite3.Error:
    pass
con.rollback()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'messages=wrong strict_problems=1' in r.stdout, \
    r.stdout
assert 'autoincrement_problems=0' in r.stdout, r.stdout
assert 'conflict_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: option survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='table'"
    " AND name='messages'").fetchone()[0]
assert 'STRICT' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db26-doctor-strict-cli-ok')
