#!/usr/bin/env python3
"""db-09: FK table-rebuild migration in tc_db_open.

db-08 wired the fk guard into doctor, but a legacy
members/tasks/messages table declared without REFERENCES
rooms(id)/agents(id) stayed that way forever: CREATE TABLE
IF NOT EXISTS keeps it, foreign_keys=ON enforces nothing,
orphans land freely. tc_db_open now rebuilds such a table
into the canonical declaration when provably safe. This
fixture builds legacy databases by hand and pins, through
the CLI init/doctor path:

- a clean legacy database (all three tables reference-free,
  non-contiguous ids, reply_to values set) migrates on
  open: exactly room_id->rooms(id) + agent_id->agents(id),
  NO ACTION, per table -- reply_to is NOT a foreign key --
  every row/id/status/created/reply_to preserved, indexes
  present, integrity + foreign_key_check clean, doctor
  healthy, and a second init changes neither rows nor
  schema (idempotent);
- enforcement is real afterwards: an orphan insert under
  foreign_keys=ON is refused, while a dangling reply_to
  still lands (it is a hint, not a reference);
- a legacy tasks table carrying an orphan row is NOT
  rebuilt (orphans>0 = no rebuild): init still succeeds,
  the row survives, tasks still declares no references,
  the clean members/messages tables do rebuild, doctor
  reports tasks=wrong/unhealthy, and a repeat init agrees
  without losing or repairing anything;
- a legacy tasks table carrying a NULL task (canonical
  NOT NULL would reject it) is likewise left untouched
  instead of failing the open or dropping the row.
"""
import os
import sqlite3
import subprocess

TABLES = ('members', 'tasks', 'messages')
INDEXES = {'idx_messages_room', 'idx_tasks_room',
            'idx_members_agent'}
EXPECTED_FKS = {('rooms', 'room_id', 'id'),
                ('agents', 'agent_id', 'id')}


def clean(path):
    for suffix in ('', '-wal', '-shm'):
        try:
            os.remove(path + suffix)
        except FileNotFoundError:
            pass


def cli(db, *args, ok=True):
    env = dict(os.environ, TEAMCHAT_DB=db)
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode,
                                   r.stdout, r.stderr)
    return r


def fks(db, table):
    con = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
    try:
        rows = con.execute(
            'PRAGMA foreign_key_list(%s)' % table).fetchall()
    finally:
        con.close()
    # id, seq, table, from, to, on_update, on_delete, match
    assert all(r[1] == 0 and r[5] == 'NO ACTION'
               and r[6] == 'NO ACTION' and r[7] == 'NONE'
               for r in rows), (table, rows)
    return {(r[2], r[3], r[4]) for r in rows}


def snapshot(db):
    con = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
    try:
        data = {t: con.execute(
            'SELECT * FROM %s ORDER BY 1, 2' % t).fetchall()
            for t in TABLES}
        schema = con.execute(
            "SELECT type, name, sql FROM sqlite_master "
            "WHERE name NOT LIKE 'sqlite_%' "
            "ORDER BY type, name").fetchall()
        return data, schema
    finally:
        con.close()


LEGACY_SCHEMA = """
CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,
  role TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,
  topic TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE members(room_id INTEGER,agent_id INTEGER,
  PRIMARY KEY(room_id,agent_id));
CREATE TABLE tasks(id INTEGER PRIMARY KEY,room_id INTEGER,
  agent_id INTEGER,task TEXT,status TEXT DEFAULT 'assigned',
  created TEXT DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE messages(id INTEGER PRIMARY KEY,room_id INTEGER,
  agent_id INTEGER,body TEXT,created TEXT DEFAULT CURRENT_TIMESTAMP,
  reply_to INTEGER DEFAULT 0);
INSERT INTO agents(id,name,role,created)
  VALUES(7,'db-09','database engineer','2026-01-01 00:00:00');
INSERT INTO agents(id,name,role,created)
  VALUES(9,'prover','mathematics','2026-01-01 00:00:01');
INSERT INTO rooms(id,name,topic,created)
  VALUES(3,'lab','upgrade lab','2026-01-01 00:00:02');
INSERT INTO members(room_id,agent_id) VALUES(3,7),(3,9);
INSERT INTO tasks(id,room_id,agent_id,task,status,created)
  VALUES(10,3,7,'legacy task','done','2026-01-02 00:00:00');
INSERT INTO tasks(id,room_id,agent_id,task,status,created)
  VALUES(20,3,9,'second task','assigned','2026-01-02 00:00:01');
INSERT INTO messages(id,room_id,agent_id,body,created,reply_to)
  VALUES(100,3,7,'legacy hello','2026-01-03 00:00:00',0);
INSERT INTO messages(id,room_id,agent_id,body,created,reply_to)
  VALUES(200,3,9,'legacy reply','2026-01-03 00:00:01',100);
"""


def make_legacy(db, extra=''):
    clean(db)
    con = sqlite3.connect(db)
    con.executescript(LEGACY_SCHEMA + extra)
    con.commit()
    for table in TABLES:  # fixture really is reference-free
        assert fks(db, table) == set(), table
    con.close()


# --- 1. Clean legacy DB rebuilds, data intact, idempotent ---
db = '/tmp/db09-fk-migration.db'
make_legacy(db)
before_data, _ = snapshot(db)
cli(db, 'init')
for table in TABLES:
    assert fks(db, table) == EXPECTED_FKS, (table, fks(db, table))
after_data, after_schema = snapshot(db)
assert after_data == before_data, (before_data, after_data)
con = sqlite3.connect(db)
indexes = {r[0] for r in con.execute(
    "SELECT name FROM sqlite_master WHERE type='index'")}
assert INDEXES <= indexes, indexes
assert con.execute('PRAGMA integrity_check').fetchone() == ('ok',)
assert con.execute('PRAGMA foreign_key_check').fetchall() == []
out = cli(db, 'doctor').stdout
assert 'fk members=present tasks=present messages=present ' \
       'fk_problems=0' in out, out
assert 'doctor: healthy' in out, out
read = cli(db, 'read', 'lab').stdout
assert '#100 db-09: legacy hello' in read, read
assert '#200 >100 prover: legacy reply' in read, read
# Idempotent: second init changes neither rows nor schema.
mid_data, mid_schema = snapshot(db)
cli(db, 'init')
assert snapshot(db) == (mid_data, mid_schema)
# Enforcement is real: orphan refused under foreign_keys=ON.
con.execute('PRAGMA foreign_keys=ON')
try:
    con.execute(
        "INSERT INTO messages(room_id,agent_id,body) "
        "VALUES(999,7,'orphan')")
    raise AssertionError('orphan insert was not refused')
except sqlite3.IntegrityError:
    con.rollback()
# reply_to is not a reference: a dangling parent still lands.
con.execute(
    "INSERT INTO messages(id,room_id,agent_id,body,reply_to) "
    "VALUES(300,3,7,'dangling reply hint',999)")
con.commit()
con.close()
print('db09-fk-migration-clean-ok')

# --- 2. Orphan row: that table is not rebuilt, rest are -----
db = '/tmp/db09-fk-migration-orphan.db'
make_legacy(db, """
INSERT INTO tasks(id,room_id,agent_id,task,status,created)
  VALUES(30,999,7,'orphan task','assigned','2026-01-02 00:00:02');
""")
before_data, _ = snapshot(db)
cli(db, 'init')  # open succeeds despite the orphan
assert fks(db, 'tasks') == set(), fks(db, 'tasks')
assert fks(db, 'members') == EXPECTED_FKS
assert fks(db, 'messages') == EXPECTED_FKS
after_data, _ = snapshot(db)
assert after_data == before_data, (before_data, after_data)
r = cli(db, 'doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'tasks=wrong' in r.stdout, r.stdout
assert 'fk_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Repeat init: still no rebuild, still nothing lost.
cli(db, 'init')
assert fks(db, 'tasks') == set()
assert snapshot(db)[0] == before_data
print('db09-fk-migration-orphan-ok')

# --- 3. NULL payload: left untouched, open does not fail ----
db = '/tmp/db09-fk-migration-null.db'
make_legacy(db, """
INSERT INTO tasks(id,room_id,agent_id,task,status,created)
  VALUES(30,3,7,NULL,'assigned','2026-01-02 00:00:02');
""")
before_data, _ = snapshot(db)
cli(db, 'init')
assert fks(db, 'tasks') == set(), fks(db, 'tasks')
assert fks(db, 'members') == EXPECTED_FKS
assert fks(db, 'messages') == EXPECTED_FKS
assert snapshot(db)[0] == before_data
r = cli(db, 'doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'tasks=wrong' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
print('db09-fk-migration-null-ok')
print('db09-fk-migration-ok')
