#!/usr/bin/env python3
"""db-11: doctor wiring of the default guard.

src/db/default_guard.c (db-04) was module-tested only, so
`teamchat doctor` could call a database healthy while a
pre-existing table lacked a declared DEFAULT db.c relies
on: CREATE TABLE IF NOT EXISTS in db.c keeps that table
forever, and the guards doctor already reports each check
one facet (indexes, pragmas, NOT NULL, name UNIQUE,
REFERENCES, column name/type/pk) -- none of which reads
dflt_value. A tasks table declared without
status TEXT DEFAULT 'assigned' then inserts a NULL status
for any writer that omits the column, unnamed. Doctor now
reports the guard beside them and folds it into its exit
verdict. This guard seeds its own databases and pins:

- a healthy database reports all six defaults present,
  default_problems=0, healthy, exit 0;
- a legacy database whose schema is exact in every facet
  doctor already checks (same columns/types/pk, NOT NULL,
  name UNIQUE, REFERENCES, indexes created on open) except
  tasks.status carries no DEFAULT flips doctor to
  unhealthy, exit nonzero, tasks_status=wrong,
  default_problems=1, while the other five defaults still
  read present and integrity/orphans/index/pragma/
  notnull/unique/fk/table all stay zero -- only the
  default verdict flips;
- doctor repairs nothing: the missing default and the
  seeded rows survive afterwards and a repeat run agrees
  byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db11-doctor-default.db'
LEGACY = '/tmp/db11-doctor-default-legacy.db'
for path in (DB, LEGACY):
    for suf in ('', '-wal', '-shm'):
        try:
            os.remove(path + suf)
        except FileNotFoundError:
            pass


def cli(db, *args, ok=True):
    env = dict(os.environ, TEAMCHAT_DB=db)
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode, r.stdout, r.stderr)
    return r


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-11', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-11', 'wire default guard into doctor')
    cli(db, 'post', 'lab', 'db-11', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert 'doctor: defaults agents_created=present ' \
       'rooms_created=present tasks_status=present ' \
       'tasks_created=present messages_created=present ' \
       'messages_reply_to=present default_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Legacy schema: byte-for-byte db.c's declarations (reply_to
# migration column included) except tasks.status has no
# DEFAULT. IF NOT EXISTS keeps it on every open.
con = sqlite3.connect(LEGACY)
con.executescript(
    "CREATE TABLE agents(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE rooms(id INTEGER PRIMARY KEY,"
    "name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE members(room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "PRIMARY KEY(room_id,agent_id));"
    "CREATE TABLE tasks(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "task TEXT NOT NULL,status TEXT,"
    "created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE messages(id INTEGER PRIMARY KEY,"
    "room_id INTEGER REFERENCES rooms(id),"
    "agent_id INTEGER REFERENCES agents(id),"
    "body TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP,"
    "reply_to INTEGER DEFAULT 0);")
con.commit()
con.close()
seed(LEGACY)

r = cli(LEGACY, 'doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'agents_created=present' in r.stdout, r.stdout
assert 'rooms_created=present' in r.stdout, r.stdout
assert 'tasks_status=wrong' in r.stdout, r.stdout
assert 'tasks_created=present' in r.stdout, r.stdout
assert 'messages_created=present' in r.stdout, r.stdout
assert 'messages_reply_to=present' in r.stdout, r.stdout
assert 'default_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the default verdict flips; data and facets are sound.
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout

# Doctor repairs nothing: missing default + rows survive,
# repeat agrees byte for byte.
con = sqlite3.connect('file:%s?mode=ro' % LEGACY, uri=True)
try:
    dflt = {row[1]: row[4] for row in
            con.execute('PRAGMA table_info(tasks)')}
    assert dflt['status'] is None, dflt
    assert con.execute(
        "SELECT task FROM tasks").fetchone() == (
        'wire default guard into doctor',)
finally:
    con.close()
r2 = cli(LEGACY, 'doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db11-doctor-default-cli-ok')
