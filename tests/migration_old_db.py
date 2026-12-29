#!/usr/bin/env python3
"""Old-DB migration fixture (test-01, owner #60 library refactor).

Builds a pre-reply_to database exactly as the old schema created it, then
opens it with the current binaries and asserts:
  1. messages.reply_to migration runs (column appears),
  2. pre-existing agent/room/task/message data survives intact,
  3. init is idempotent (second open does not fail or duplicate),
  4. a reply post round-trips through both CLI and HTTP server paths.

Guards step-1 db module split: if migration breaks, CI goes red here
instead of silently corrupting a live database.
"""
import os
import sqlite3
import subprocess
import time
import urllib.parse
import urllib.request

OLD_SCHEMA = """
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
INSERT INTO members(room_id,agent_id) VALUES(1,1);
INSERT INTO tasks(id,room_id,agent_id,task) VALUES(1,1,1,'old task');
INSERT INTO messages(id,room_id,agent_id,body) VALUES(1,1,1,'old hello');
"""


def make_old_db(path):
    for suffix in ('', '-wal', '-shm'):
        try:
            os.remove(path + suffix)
        except FileNotFoundError:
            pass
    con = sqlite3.connect(path)
    con.executescript(OLD_SCHEMA)
    con.commit()
    cols = [r[1] for r in con.execute('PRAGMA table_info(messages)')]
    assert 'reply_to' not in cols, cols  # fixture really is pre-migration
    con.close()


def cli(db, *args):
    env = dict(os.environ, TEAMCHAT_DB=db)
    out = subprocess.run(['./teamchat', *args], env=env,
                         capture_output=True, text=True)
    assert out.returncode == 0, (args, out.stdout, out.stderr)
    return out.stdout


def check_migrated(db):
    con = sqlite3.connect(db)
    cols = [r[1] for r in con.execute('PRAGMA table_info(messages)')]
    assert 'reply_to' in cols, cols
    assert con.execute(
        "SELECT body,reply_to FROM messages WHERE id=1").fetchone() == \
        ('old hello', 0)
    assert con.execute(
        "SELECT task FROM tasks WHERE id=1").fetchone() == ('old task',)
    assert con.execute(
        "SELECT name FROM agents WHERE id=1").fetchone() == ('prover',)
    con.close()


# --- CLI path: migrate, data intact, idempotent, reply round-trip ---
db = '/tmp/teamchat-old-cli.db'
make_old_db(db)
cli(db, 'init')
check_migrated(db)
cli(db, 'init')  # idempotent: second open must not fail or duplicate
check_migrated(db)
read = cli(db, 'read', 'lab')
assert '#1 prover: old hello' in read, read
cli(db, 'post', 'lab', 'prover', '@1', 'reply after migration')
read = cli(db, 'read', 'lab')
assert '#2 >1 prover: reply after migration' in read, read
print('old-db-cli-migration-ok')

# --- Server path: same old DB opened by teamserver migrates too ---
db = '/tmp/teamchat-old-server.db'
make_old_db(db)
env = dict(os.environ, TEAMCHAT_DB=db)
srv = subprocess.Popen(['./teamserver', '18100'], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
try:
    msgs = None
    for _ in range(50):
        try:
            msgs = urllib.request.urlopen(
                'http://127.0.0.1:18100/api/messages?room=lab',
                timeout=2).read().decode()
            break
        except Exception:
            time.sleep(0.1)
    assert msgs is not None, 'server did not come up'
    assert '#1 prover: old hello' in msgs, msgs
    check_migrated(db)
    data = urllib.parse.urlencode(
        {'room': 'lab', 'agent': 'prover',
         'body': 'server reply after migration', 'reply_to': '1'}).encode()
    urllib.request.urlopen('http://127.0.0.1:18100/api/post', data).read()
    msgs = urllib.request.urlopen(
        'http://127.0.0.1:18100/api/messages?room=lab').read().decode()
    assert '#2 >1 prover: server reply after migration' in msgs, msgs
finally:
    srv.terminate()
    srv.wait(timeout=5)
print('old-db-server-migration-ok')
