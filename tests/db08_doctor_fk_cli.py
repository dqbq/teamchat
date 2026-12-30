#!/usr/bin/env python3
"""db-08: doctor wiring of the foreign-key guard.

src/db/fk_guard.c (db-02) was module-tested only, so
`teamchat doctor` could call a database healthy while a
pre-existing members/tasks/messages table lacked the
REFERENCES rooms(id)/agents(id) declarations db.c makes --
CREATE TABLE IF NOT EXISTS keeps that table forever,
foreign_keys=ON then enforces nothing, orphan rows land
freely, and the fk_violations count doctor already reports
stays zero because no reference exists to violate. Doctor
now reports the guard beside the index/pragma/notnull/unique
guards and folds it into its exit verdict. This guard seeds
its own database through the CLI and pins:

- a healthy database reports all three reference sets
  present, fk_problems=0, healthy, exit 0;
- a legacy tasks table rebuilt without REFERENCES (the exact
  shape IF NOT EXISTS would keep, columns/defaults retained)
  flips doctor to unhealthy, exit nonzero, tasks=wrong,
  fk_problems=1, while members/messages and the
  index/notnull/unique guards still read clean and
  integrity/orphans/fk_violations stay zero;
- doctor repairs nothing: tasks still declares no foreign
  keys afterwards and a repeat run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db08-doctor-fk.db'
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


def tasks_fk_count():
    con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
    try:
        return len(con.execute(
            'PRAGMA foreign_key_list(tasks)').fetchall())
    finally:
        con.close()


cli('init')
cli('agent', 'db-08', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-08', 'wire fk guard into doctor')
cli('post', 'lab', 'db-08', 'hello')

out = cli('doctor').stdout
assert 'doctor: fk members=present tasks=present ' \
       'messages=present fk_problems=0' in out, out
assert 'doctor: healthy' in out, out
assert tasks_fk_count() == 2

# Legacy tasks without REFERENCES: rebuild exactly as db.c
# declares it except room_id/agent_id lose their references,
# preserving the row. legacy_alter_table keeps the tasks
# index naming intact through the rename; dropping the old
# table drops idx_tasks_room with it, and db.c recreates
# that index on the new table at next open, so the index
# guard honestly reads present again.
con = sqlite3.connect(DB)
con.execute('PRAGMA foreign_keys=OFF')
con.execute('PRAGMA legacy_alter_table=ON')
con.execute('ALTER TABLE tasks RENAME TO tasks_old')
con.execute('CREATE TABLE tasks(id INTEGER PRIMARY KEY,'
            'room_id INTEGER,agent_id INTEGER,'
            'task TEXT NOT NULL,'
            "status TEXT DEFAULT 'assigned',"
            'created TEXT DEFAULT CURRENT_TIMESTAMP)')
con.execute('INSERT INTO tasks SELECT * FROM tasks_old')
con.execute('DROP TABLE tasks_old')
con.commit()
con.close()
assert tasks_fk_count() == 0

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'members=present' in r.stdout, r.stdout
assert 'tasks=wrong' in r.stdout, r.stdout
assert 'messages=present' in r.stdout, r.stdout
assert 'fk_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the reference verdict flips; data itself is sound and
# no declared reference exists for fk_violations to count.
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout

# Doctor repairs nothing: still no references, repeat agrees.
assert tasks_fk_count() == 0
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db08-doctor-fk-cli-ok')
