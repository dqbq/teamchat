#!/usr/bin/env python3
"""db-06: doctor wiring of the not-null guard.

src/db/notnull_guard.c (db-05) was module-tested only, so
`teamchat doctor` could call a database healthy while a
pre-existing table declared a payload column nullable --
CREATE TABLE IF NOT EXISTS in db.c keeps that table forever,
and a NULL role/topic/task/body then lands with nothing
naming the cause. Doctor now reports the guard beside the
index/pragma guards and folds it into its exit verdict.
This guard seeds its own database through the CLI and pins:

- a healthy database reports all four payload columns
  present, notnull_problems=0, healthy, exit 0;
- a legacy rooms table rebuilt with a nullable topic (the
  exact shape IF NOT EXISTS would keep) flips doctor to
  unhealthy, exit nonzero, rooms_topic=wrong,
  notnull_problems=1, while the other three columns still
  read present and integrity/orphans stay zero;
- doctor repairs nothing: topic is still nullable
  afterwards and a repeat run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db06-doctor-notnull.db'
for suf in ('', '-wal', '-shm'):
    try:
        os.remove(DB + suf)
    except FileNotFoundError:
        pass
env = dict(os.environ, TEAMCHAT_DB=DB)


def cli(*args, ok=True):
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode, r.stdout, r.stderr)
    return r


def topic_notnull():
    con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
    try:
        for row in con.execute('PRAGMA table_info(rooms)'):
            if row[1] == 'topic':
                return row[3]
        return None
    finally:
        con.close()


cli('init')
cli('agent', 'db-06', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-06', 'wire notnull guard into doctor')
cli('post', 'lab', 'db-06', 'hello')

out = cli('doctor').stdout
assert 'doctor: notnull agents_role=present rooms_topic=present ' \
       'tasks_task=present messages_body=present ' \
       'notnull_problems=0' in out, out
assert 'doctor: healthy' in out, out
assert topic_notnull() == 1

# Legacy nullable topic: rebuild rooms exactly as db.c declares
# it except topic loses NOT NULL, preserving the seeded row.
# legacy_alter_table keeps child FK references naming "rooms"
# instead of following the rename to rooms_old.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute('PRAGMA legacy_alter_table=ON')
con.execute('ALTER TABLE rooms RENAME TO rooms_old')
con.execute('CREATE TABLE rooms(id INTEGER PRIMARY KEY,'
            'name TEXT UNIQUE NOT NULL,topic TEXT,'
            'created TEXT DEFAULT CURRENT_TIMESTAMP)')
con.execute('INSERT INTO rooms SELECT * FROM rooms_old')
con.execute('DROP TABLE rooms_old')
con.commit()
con.close()
assert topic_notnull() == 0

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'agents_role=present' in r.stdout, r.stdout
assert 'rooms_topic=wrong' in r.stdout, r.stdout
assert 'tasks_task=present' in r.stdout, r.stdout
assert 'messages_body=present' in r.stdout, r.stdout
assert 'notnull_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the declaration verdict flips; data itself is sound.
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout

# Doctor repairs nothing: still nullable, repeat agrees.
assert topic_notnull() == 0
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db06-doctor-notnull-cli-ok')
