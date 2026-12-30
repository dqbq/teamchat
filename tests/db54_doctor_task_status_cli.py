#!/usr/bin/env python3
"""db-54: doctor wiring of the
task-status guard.

The stored tasks.status
vocabulary is closed: assigned
(schema default), working,
blocked and done (the
task-status command), order
(server kind marker on an owner
order) and received (page badge
spelling). A foreign writer can
still store 'banana': typeof
reports 'text' (db-48), it is
not '' (db-49), it is valid
UTF-8 (db-50), holds no NUL
(db-51), no control (db-52) and
its created stamp parses
(db-53), while integrity, FK,
orphans, table, notnull and
unique facets all pass. Readers
bucket it nowhere. Doctor now
reports the task-status guard
beside the others and folds it
into its exit status:

- a CLI-created database with an
  assigned task and an order task
  reports task_status clean,
  task_status_problems=0,
  healthy, exit 0;
- a foreign 'banana' status
  flips doctor to unhealthy,
  exit nonzero, tasks wrong,
  task_status_problems=1, while
  integrity, FK, orphans, table,
  notnull, unique, text_storage,
  empty_payload, utf8_text,
  nul_text, control_text and
  created_stamp facets stay
  clean;
- doctor repairs nothing: the
  bad-status row survives, a
  repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db54-doctor-task-status.db'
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
        assert r.returncode == 0, (args, r.returncode,
                                   r.stdout, r.stderr)
    return r


cli('init')
cli('agent', 'db-54', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-54',
    'wire task status guard')
cli('post', 'lab', 'db-54', 'hello status')

# An owner-order row exactly as the
# server stamps it stays clean.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task,'
    "status) VALUES(1,1,'@brainGAS order',"
    "'order')")
con.commit()
con.close()

out = cli('doctor').stdout
assert ('doctor: task_status tasks=clean '
        'task_status_problems=0') in out, out
assert 'doctor: healthy' in out, out

# A foreign status no write edge
# stores: references stay exact
# and the value is stored as
# text, non-empty, valid UTF-8,
# NUL- and control-free with a
# parsing stamp, so every other
# facet stays clean; pre-db-54
# doctor read this healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task,'
    "status) VALUES(1,1,'foreign task',"
    "'banana')")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM tasks'
    " WHERE typeof(status)='text'").fetchone()[0]
assert n == 3, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: task_status tasks=wrong '
        'task_status_problems=1') in r.stdout, \
    r.stdout
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'text_storage_problems=0' in r.stdout, \
    r.stdout
assert 'empty_payload_problems=0' in r.stdout, \
    r.stdout
assert 'utf8_text_problems=0' in r.stdout, r.stdout
assert 'nul_text_problems=0' in r.stdout, r.stdout
assert 'control_text_problems=0' in r.stdout, \
    r.stdout
assert 'created_stamp_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# bad-status row survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM tasks'
    " WHERE status='banana'"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db54-doctor-task-status-cli-ok')
