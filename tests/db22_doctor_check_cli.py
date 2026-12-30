#!/usr/bin/env python3
"""db-22: doctor wiring of the CHECK-constraint guard.

db.c declares no CHECK constraint, and no guard doctor
already reports looks for one -- a hand-added CHECK on a
canonical table passed them all while legitimate writes
failed as scattered constraint errors, and doctor called
such a database healthy with nothing naming the cause.
Doctor now reports the check guard beside the others and
folds it into its exit status:

- a CLI-created database reports checks all clean,
  check_problems=0, healthy, exit 0;
- messages rebuilt byte-identical except a body-length
  CHECK flips doctor to unhealthy, exit nonzero,
  messages=wrong, check_problems=1 -- and the constraint
  really does refuse a longer post (the CLI prints id
  #-1 for the refused insert, as db-19 pinned, and no
  row lands);
- doctor repairs nothing: the CHECK survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db22-doctor-check.db'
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
cli('agent', 'db-22', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-22', 'wire check guard into doctor')
cli('post', 'lab', 'db-22', 'hello')

out = cli('doctor').stdout
assert ('doctor: checks agents=clean rooms=clean '
        'members=clean tasks=clean messages=clean '
        'check_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Hand-added CHECK: same columns, types, defaults,
# references and index as db.c declares, so every other
# facet stays exact and pre-db-22 doctor read this
# database healthy.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute(
    "CREATE TABLE messages_new(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT NOT NULL CHECK(length(body) <= 5),"
    "created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER DEFAULT 0)")
con.execute('INSERT INTO messages_new SELECT * FROM messages')
con.execute('DROP TABLE messages')
con.execute('ALTER TABLE messages_new RENAME TO messages')
con.execute(
    'CREATE INDEX idx_messages_room ON messages(room_id,id)')
con.commit()
con.close()

# The constraint is live, not theoretical: a post longer
# than five characters is refused and lands nothing.
r = cli('post', 'lab', 'db-22', 'hello world', ok=False)
assert '#-1 db-22: hello world' in r.stdout, r.stdout
con = sqlite3.connect(DB)
bodies = [row[0] for row in con.execute(
    'SELECT body FROM messages ORDER BY id')]
assert bodies == ['hello'], bodies
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'messages=wrong check_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: CHECK survives, repeat agrees.
con = sqlite3.connect(DB)
sql = con.execute(
    "SELECT sql FROM sqlite_master WHERE type='table'"
    " AND name='messages'").fetchone()[0]
assert 'CHECK' in sql, sql
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db22-doctor-check-cli-ok')
