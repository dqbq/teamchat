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
  is rebuilt by the db-09 FK migration on the next open, so
  doctor -- which opens through tc_db_open -- reports
  tasks=present, fk_problems=0, healthy, exit 0, with the
  index/notnull/unique guards still clean and
  integrity/orphans/fk_violations zero (db-09's own fixture
  pins the migration itself, incl. the orphan case where
  no rebuild happens and doctor stays unhealthy);
- the repair is idempotent: tasks declares both references
  afterwards and a repeat doctor run agrees byte for byte.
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

out = cli('doctor').stdout
assert 'members=present' in out, out
assert 'tasks=present' in out, out
assert 'messages=present' in out, out
assert 'fk_problems=0' in out, out
assert 'doctor: healthy' in out, out
assert 'integrity_errors=0' in out, out
assert 'fk_violations=0' in out, out
assert 'orphans=0' in out, out
assert 'index_problems=0' in out, out
assert 'notnull_problems=0' in out, out
assert 'unique_problems=0' in out, out

# The db-09 migration repaired the declaration on open and
# is idempotent: both references present, repeat agrees.
assert tasks_fk_count() == 2
assert cli('doctor').stdout == out

print('db08-doctor-fk-cli-ok')
