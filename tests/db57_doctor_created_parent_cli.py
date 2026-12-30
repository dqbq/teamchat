#!/usr/bin/env python3
"""db-57: doctor wiring of the
created-parent guard.

created is stamped only by the
CURRENT_TIMESTAMP default and a
task/message is stored only
once its room and agent exist,
so a child stamp never precedes
either parent's. A foreign
message backdated before both
parents is calendar-real
(db-53), text (db-48), non-empty
(db-49), valid UTF-8 (db-50),
NUL-free (db-51), control-free
(db-52), not after the clock
(db-55) and, as the only
message, stepping backwards
against no predecessor (db-56),
while integrity, FK, orphans,
table, notnull and unique
facets all pass; the child then
claims to predate its own room
and author. Doctor now reports
the created-parent guard beside
the others and folds it into
its exit status:

- a CLI-created database
  reports created_parent clean
  on all four relations,
  created_parent_problems=0,
  healthy, exit 0;
- a foreign backdated message
  flips doctor to unhealthy,
  exit nonzero, both messages
  relations wrong,
  created_parent_problems=2,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text, nul_text,
  control_text, created_stamp,
  task_status, future_created
  and created_order facets stay
  clean;
- doctor repairs nothing: the
  backdated row survives, a
  repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db57-doctor-created-parent.db'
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
cli('agent', 'db-57', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-57',
    'wire created parent guard')
cli('post', 'lab', 'db-57', 'hello parent')

out = cli('doctor').stdout
assert ('doctor: created_parent tasks_room=clean '
        'tasks_agent=clean messages_room=clean '
        'messages_agent=clean '
        'created_parent_problems=0') in out, out
assert 'doctor: healthy' in out, out

# A foreign backdated message:
# every other facet stays clean;
# pre-db-57 doctor read this
# healthy.
con = sqlite3.connect(DB)
con.execute(
    "UPDATE messages SET "
    "created='2000-01-01 00:00:00' WHERE id=1")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE created='2000-01-01 00:00:00'"
).fetchone()[0]
assert n == 1, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: created_parent tasks_room=clean '
        'tasks_agent=clean messages_room=wrong '
        'messages_agent=wrong '
        'created_parent_problems=2') in r.stdout, \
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
assert 'task_status_problems=0' in r.stdout, r.stdout
assert 'future_created_problems=0' in r.stdout, \
    r.stdout
assert 'created_order_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# backdated row survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE created='2000-01-01 00:00:00'"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db57-doctor-created-parent-cli-ok')
