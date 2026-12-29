#!/usr/bin/env python3
"""user_version migration guard (db-02).

Before this guard PRAGMA user_version was documented unset (0)
and never checked, so an older binary would silently open a
database written by a newer schema and run CREATE IF NOT
EXISTS / ALTER against it. tc_db_open now reads the version
before any schema write: 0 (legacy) migrates then stamps 1,
1 opens as-is, negative or newer is refused untouched.

Pinned here through the CLI init path (tc_db_open):
  1. a fresh DB stamps user_version=1, is usable, and a second
     init is idempotent (still 1, data intact);
  2. a legacy pre-reply_to DB (user_version=0) migrates with
     data intact and stamps 1;
  3. a future DB (user_version=99) with only some tables is
     refused AND unmutated: the missing tables are still
     missing afterwards, proving the check precedes CREATE;
  4. a negative user_version is refused, version unchanged.
"""
import os
import sqlite3
import subprocess


def clean(path):
    for suffix in ('', '-wal', '-shm'):
        try:
            os.remove(path + suffix)
        except FileNotFoundError:
            pass


def cli(db, *args, ok=True):
    env = dict(os.environ, TEAMCHAT_DB=db)
    out = subprocess.run(['./teamchat', *args], env=env,
                         capture_output=True, text=True)
    if ok:
        assert out.returncode == 0, (args, out.stdout, out.stderr)
    return out


def user_version(db):
    con = sqlite3.connect(db)
    got = con.execute('PRAGMA user_version').fetchone()[0]
    con.close()
    return got


def tables(db):
    con = sqlite3.connect(db)
    got = {r[0] for r in con.execute(
        "SELECT name FROM sqlite_master WHERE type='table'")}
    con.close()
    return got


# --- 1. Fresh DB stamps 1, usable, idempotent ----------------------
db = '/tmp/teamchat-user-version-fresh.db'
clean(db)
cli(db, 'init')
assert user_version(db) == 1, user_version(db)
cli(db, 'agent', 'prover', 'mathematics')
cli(db, 'room', 'lab', 'upgrade lab')
cli(db, 'assign', 'lab', 'prover', 'stamp check')
cli(db, 'post', 'lab', 'prover', 'stamped hello')
cli(db, 'init')  # idempotent: no re-stamp churn, data intact
assert user_version(db) == 1, user_version(db)
assert '#1 prover: stamped hello' in cli(db, 'read', 'lab').stdout
print('user-version-fresh-stamp-ok')

# --- 2. Legacy pre-reply_to DB migrates and stamps -----------------
db = '/tmp/teamchat-user-version-legacy.db'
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
  body TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);
INSERT INTO agents(id,name,role) VALUES(1,'prover','mathematics');
INSERT INTO rooms(id,name,topic) VALUES(1,'lab','upgrade lab');
INSERT INTO messages(id,room_id,agent_id,body) VALUES(1,1,1,'legacy hello');
""")
con.commit()
assert con.execute('PRAGMA user_version').fetchone() == (0,)
cols = [r[1] for r in con.execute('PRAGMA table_info(messages)')]
assert 'reply_to' not in cols, cols  # fixture really is legacy
con.close()
cli(db, 'init')
assert user_version(db) == 1, user_version(db)
con = sqlite3.connect(db)
assert con.execute(
    "SELECT body,reply_to FROM messages WHERE id=1").fetchone() == \
    ('legacy hello', 0)
con.close()
print('user-version-legacy-migration-ok')

# --- 3. Future DB refused before any schema mutation ---------------
db = '/tmp/teamchat-user-version-future.db'
clean(db)
con = sqlite3.connect(db)
con.executescript("""
CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,
  role TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);
INSERT INTO agents(id,name,role) VALUES(1,'future','newer schema');
PRAGMA user_version=99;
""")
con.commit()
con.close()
assert tables(db) == {'agents'}, tables(db)
out = cli(db, 'init', ok=False)
assert out.returncode != 0, (out.stdout, out.stderr)
# No mutation: version kept, missing tables still missing, row kept.
assert user_version(db) == 99, user_version(db)
assert tables(db) == {'agents'}, tables(db)
con = sqlite3.connect(db)
assert con.execute(
    "SELECT name FROM agents WHERE id=1").fetchone() == ('future',)
con.close()
print('user-version-future-refused-ok')

# --- 4. Negative version refused, unchanged -------------------------
db = '/tmp/teamchat-user-version-negative.db'
clean(db)
con = sqlite3.connect(db)
con.execute('PRAGMA user_version=-1')
con.commit()
con.close()
out = cli(db, 'init', ok=False)
assert out.returncode != 0, (out.stdout, out.stderr)
assert user_version(db) == -1, user_version(db)
assert tables(db) == set(), tables(db)
print('user-version-negative-refused-ok')
print('db-user-version-guard-ok')
