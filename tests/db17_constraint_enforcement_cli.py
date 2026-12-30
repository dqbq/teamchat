#!/usr/bin/env python3
"""db-17: declared constraints actually reject bad writes.

The db-06..db-11 doctor guards pin constraint
DECLARATIONS (notnull/unique/fk/table/default facets),
but none of them proves SQLite ENFORCES those
declarations on a database the CLI itself created. A
schema that declared UNIQUE/NOT NULL/REFERENCES yet
accepted a violating row would pass every facet guard
while corrupting identity and referential integrity.
This guard seeds its own database through the CLI and
pins, with PRAGMA foreign_keys=ON asserted live so the
FK cases cannot pass vacuously:

- duplicate agents.name and rooms.name are rejected
  (UNIQUE), NULL agents.role and NULL messages.body
  are rejected (NOT NULL), a duplicate members
  (room_id, agent_id) pair is rejected (composite PK),
  and members/messages rows naming a missing room or
  agent are rejected (REFERENCES);
- every rejection is sqlite3.IntegrityError and lands
  nothing: row counts are unchanged afterwards;
- after all rejections PRAGMA integrity_check is 'ok',
  PRAGMA foreign_key_check is empty, and doctor
  reports integrity_errors=0, fk_violations=0,
  orphans=0, healthy, exit 0;
- the database is not wedged by the rejections: a
  legitimate CLI post still lands and doctor stays
  healthy on a repeat run.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db17-constraint-enforcement.db'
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
cli('agent', 'db-17', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-17', 'constraint enforcement')
cli('post', 'lab', 'db-17', 'seed message')

con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=ON')
assert con.execute('PRAGMA foreign_keys').fetchone() == (1,)
agent = con.execute(
    "SELECT id FROM agents WHERE name = 'db-17'").fetchone()[0]
room = con.execute(
    "SELECT id FROM rooms WHERE name = 'lab'").fetchone()[0]
tables = ('agents', 'rooms', 'members', 'tasks', 'messages')


def counts():
    return {t: con.execute(
        'SELECT COUNT(*) FROM %s' % t).fetchone()[0]
        for t in tables}


before = counts()
assert before['agents'] == 1 and before['rooms'] == 1, before
assert before['members'] == 1 and before['messages'] == 1, before

# Each violating write must be refused by SQLite itself.
violations = [
    # UNIQUE identity: same agent / room name twice.
    ("INSERT INTO agents(name, role) VALUES('db-17', 'clone')", ()),
    ("INSERT INTO rooms(name, topic) VALUES('lab', 'clone')", ()),
    # NOT NULL payload.
    ("INSERT INTO agents(name, role) VALUES('db17-null', NULL)", ()),
    ("INSERT INTO rooms(name, topic) VALUES('db17-null', NULL)", ()),
    ("INSERT INTO messages(room_id, agent_id, body) "
     "VALUES(?, ?, NULL)", (room, agent)),
    ("INSERT INTO tasks(room_id, agent_id, task) "
     "VALUES(?, ?, NULL)", (room, agent)),
    # Composite PRIMARY KEY: same membership twice.
    ("INSERT INTO members(room_id, agent_id) VALUES(?, ?)",
     (room, agent)),
    # REFERENCES: parents that do not exist.
    ("INSERT INTO members(room_id, agent_id) VALUES(999999, ?)",
     (agent,)),
    ("INSERT INTO members(room_id, agent_id) VALUES(?, 999999)",
     (room,)),
    ("INSERT INTO messages(room_id, agent_id, body) "
     "VALUES(999999, ?, 'orphan room')", (agent,)),
    ("INSERT INTO messages(room_id, agent_id, body) "
     "VALUES(?, 999999, 'orphan agent')", (room,)),
    ("INSERT INTO tasks(room_id, agent_id, task) "
     "VALUES(999999, ?, 'orphan task')", (agent,)),
]
for sql, params in violations:
    try:
        con.execute(sql, params)
    except sqlite3.IntegrityError:
        con.rollback()
    else:
        raise AssertionError('write accepted: %s %r' % (sql, params))

# Nothing landed, and the file itself is sound.
assert counts() == before, (counts(), before)
assert con.execute('PRAGMA integrity_check').fetchone() == ('ok',)
assert con.execute('PRAGMA foreign_key_check').fetchall() == []
con.close()

out = cli('doctor').stdout
assert 'integrity_errors=0' in out, out
assert 'fk_violations=0' in out, out
assert 'orphans=0' in out, out
assert 'doctor: healthy' in out, out

# Rejections did not wedge the database: a real post lands.
cli('post', 'lab', 'db-17', 'post after rejections')
out2 = cli('doctor').stdout
assert 'doctor: healthy' in out2, out2
con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    assert con.execute(
        'SELECT COUNT(*) FROM messages').fetchone() == (2,)
finally:
    con.close()

print('db17-constraint-enforcement-cli-ok')
