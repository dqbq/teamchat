#!/usr/bin/env python3
"""db-59: doctor wiring of the
null-default guard.

tasks.status is stamped only
by its DEFAULT 'assigned' and
no write edge sets it NULL,
so a stored NULL is foreign
even though an explicit NULL
beats a DEFAULT. The default
guard reads only the declared
dflt_value, the notnull guard
scopes role/topic/task/body,
task status db-54 skips a
NULL and text storage db-48
allows typeof null, while
integrity, FK, orphans, table,
notnull, unique and
null_created facets all pass;
readers then COALESCE the
status to 'assigned'. Doctor
now reports the null-default
guard beside the others and
folds it into its exit status:

- a CLI-created database
  reports null_default clean,
  null_default_problems=0,
  healthy, exit 0; a NULL
  reply_to opener (the legacy
  spelling db-13 pins healthy)
  keeps it healthy;
- a foreign NULL-status task
  flips doctor to unhealthy,
  exit nonzero, tasks_status
  wrong, null_default_problems
  =1, while integrity, FK,
  orphans, table, notnull,
  unique, default, text_storage,
  task_status and null_created
  facets stay clean;
- doctor repairs nothing: the
  NULL row survives, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db59-doctor-null-default.db'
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
cli('agent', 'db-59', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-59',
    'wire null default guard')
cli('post', 'lab', 'db-59', 'hello default')

out = cli('doctor').stdout
assert ('doctor: null_default tasks_status=clean '
        'null_default_problems=0') in out, out
assert 'doctor: healthy' in out, out

# NULL reply_to is the legacy
# opener spelling (db-13):
# doctor stays healthy.
con = sqlite3.connect(DB)
con.execute(
    'UPDATE messages SET reply_to=NULL'
    ' WHERE id=1')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'null_default_problems=0' in out, out
assert 'doctor: healthy' in out, out

# A foreign NULL-status task:
# every other facet stays clean;
# pre-db-59 doctor read this
# healthy.
con = sqlite3.connect(DB)
con.execute(
    'UPDATE tasks SET status=NULL'
    ' WHERE id=1')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM tasks'
    ' WHERE status IS NULL'
).fetchone()[0]
assert n == 1, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: null_default tasks_status=wrong '
        'null_default_problems=1') in r.stdout, \
    r.stdout
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'default_problems=0' in r.stdout, r.stdout
assert 'text_storage_problems=0' in r.stdout, \
    r.stdout
assert 'task_status_problems=0' in r.stdout, \
    r.stdout
assert 'null_created_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: NULL
# row survives, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM tasks'
    ' WHERE status IS NULL'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db59-doctor-null-default-cli-ok')
