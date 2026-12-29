#!/usr/bin/env python3
"""Partial-migration fixture (test-02).

test-01's old-DB fixture covers the pre-reply_to state; its stated gap
(upgrade-lab #173) was 0-byte and partially-migrated databases. This
fixture asserts, through the CLI init path (tc_db_open):
  1. a 0-byte DB file initialises to the full schema and is usable,
  2. a DB with only some tables (agents/rooms, with data) gains the
     missing tables and indexes with existing data intact,
  3. a DB whose tables exist (reply_to already migrated) but whose
     indexes are missing gains the indexes, data intact,
  4. init is idempotent in every case: re-running it neither fails,
     duplicates rows, nor loses data.

Corrupt/garbage files are deliberately out of scope: what init should
do with a non-SQLite file is an error-handling decision, not a
migration one.
"""
import os
import sqlite3
import subprocess

TABLES = {'agents', 'rooms', 'members', 'tasks', 'messages'}
INDEXES = {'idx_messages_room', 'idx_tasks_room', 'idx_members_agent'}


def clean(path):
    for suffix in ('', '-wal', '-shm'):
        try:
            os.remove(path + suffix)
        except FileNotFoundError:
            pass


def cli(db, *args):
    env = dict(os.environ, TEAMCHAT_DB=db)
    out = subprocess.run(['./teamchat', *args], env=env,
                         capture_output=True, text=True)
    assert out.returncode == 0, (args, out.stdout, out.stderr)
    return out.stdout


def check_full_schema(db):
    con = sqlite3.connect(db)
    tables = {r[0] for r in con.execute(
        "SELECT name FROM sqlite_master WHERE type='table'")}
    assert TABLES <= tables, tables
    indexes = {r[0] for r in con.execute(
        "SELECT name FROM sqlite_master WHERE type='index'")}
    assert INDEXES <= indexes, indexes
    cols = [r[1] for r in con.execute('PRAGMA table_info(messages)')]
    assert 'reply_to' in cols, cols
    assert con.execute('PRAGMA integrity_check').fetchone() == ('ok',)
    con.close()


def counts(db):
    con = sqlite3.connect(db)
    got = {t: con.execute('SELECT COUNT(*) FROM ' + t).fetchone()[0]
           for t in sorted(TABLES)}
    con.close()
    return got


# --- 1. 0-byte DB file: init builds full schema, then usable -------
db = '/tmp/teamchat-zero-byte.db'
clean(db)
open(db, 'wb').close()
assert os.path.getsize(db) == 0
cli(db, 'init')
check_full_schema(db)
cli(db, 'agent', 'prover', 'mathematics')
cli(db, 'room', 'lab', 'upgrade lab')
cli(db, 'assign', 'lab', 'prover', 'first task')
cli(db, 'post', 'lab', 'prover', 'first after zero byte')
read = cli(db, 'read', 'lab')
assert '#1 prover: first after zero byte' in read, read
before = counts(db)
cli(db, 'init')  # idempotent
check_full_schema(db)
assert counts(db) == before, (before, counts(db))
print('zero-byte-db-ok')

# --- 2. Only some tables: agents/rooms with data, rest missing -----
db = '/tmp/teamchat-partial-tables.db'
clean(db)
con = sqlite3.connect(db)
con.executescript("""
CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,
  role TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,
  topic TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);
INSERT INTO agents(id,name,role) VALUES(1,'prover','mathematics');
INSERT INTO rooms(id,name,topic) VALUES(1,'lab','upgrade lab');
""")
con.commit()
tables = {r[0] for r in con.execute(
    "SELECT name FROM sqlite_master WHERE type='table'")}
assert tables == {'agents', 'rooms'}, tables  # fixture really is partial
con.close()
cli(db, 'init')
check_full_schema(db)
con = sqlite3.connect(db)
assert con.execute(
    "SELECT name,role FROM agents WHERE id=1").fetchone() == \
    ('prover', 'mathematics')
assert con.execute(
    "SELECT name,topic FROM rooms WHERE id=1").fetchone() == \
    ('lab', 'upgrade lab')
con.close()
# The newly created tables must work, not merely exist.
cli(db, 'assign', 'lab', 'prover', 'task after partial migration')
cli(db, 'post', 'lab', 'prover', 'hello after partial migration')
read = cli(db, 'read', 'lab')
assert '#1 prover: hello after partial migration' in read, read
before = counts(db)
cli(db, 'init')  # idempotent: no duplicate agent/room/task/message
check_full_schema(db)
assert counts(db) == before, (before, counts(db))
print('partial-tables-db-ok')

# --- 3. Tables + reply_to present, indexes missing ------------------
db = '/tmp/teamchat-missing-indexes.db'
clean(db)
con = sqlite3.connect(db)
con.executescript("""
CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,
  role TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,
  topic TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE members(room_id INTEGER,agent_id INTEGER,
  PRIMARY KEY(room_id,agent_id));
CREATE TABLE tasks(id INTEGER PRIMARY KEY,room_id INTEGER,agent_id INTEGER,
  task TEXT NOT NULL,status TEXT DEFAULT 'assigned',
  created TEXT DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE messages(id INTEGER PRIMARY KEY,room_id INTEGER,agent_id INTEGER,
  body TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP,
  reply_to INTEGER DEFAULT 0);
INSERT INTO agents(id,name,role) VALUES(1,'prover','mathematics');
INSERT INTO rooms(id,name,topic) VALUES(1,'lab','upgrade lab');
INSERT INTO members(room_id,agent_id) VALUES(1,1);
INSERT INTO tasks(id,room_id,agent_id,task) VALUES(1,1,1,'kept task');
INSERT INTO messages(id,room_id,agent_id,body,reply_to)
  VALUES(1,1,1,'kept hello',0);
""")
con.commit()
indexes = {r[0] for r in con.execute(
    "SELECT name FROM sqlite_master WHERE type='index'")}
assert not (INDEXES & indexes), indexes  # fixture really lacks indexes
con.close()
cli(db, 'init')
check_full_schema(db)
con = sqlite3.connect(db)
assert con.execute(
    "SELECT body,reply_to FROM messages WHERE id=1").fetchone() == \
    ('kept hello', 0)
assert con.execute(
    "SELECT task FROM tasks WHERE id=1").fetchone() == ('kept task',)
con.close()
before = counts(db)
cli(db, 'init')  # idempotent
check_full_schema(db)
assert counts(db) == before, (before, counts(db))
read = cli(db, 'read', 'lab')
assert '#1 prover: kept hello' in read, read
print('missing-indexes-db-ok')
print('partial-migration-ok')
