#!/usr/bin/env python3
"""db-58: doctor wiring of the
null-created guard.

created is stamped only by the
CURRENT_TIMESTAMP default and no
write edge sets one, so a stored
NULL is foreign even though an
explicit NULL beats a DEFAULT.
The default guard reads only the
declared dflt_value, the notnull
guard scopes role/topic/task/
body, text storage db-48 allows
typeof null and the stamp facets
db-53/55/56/57 skip a NULL,
while integrity, FK, orphans,
table, notnull and unique
facets all pass; readers then
COALESCE the stamp to '' and
created ordering/ageing lose
the row's birth. Doctor now
reports the null-created guard
beside the others and folds it
into its exit status:

- a CLI-created database
  reports null_created clean on
  all four tables,
  null_created_problems=0,
  healthy, exit 0;
- a foreign NULL-created message
  flips doctor to unhealthy,
  exit nonzero, messages wrong,
  null_created_problems=1, while
  integrity, FK, orphans, table,
  notnull, unique, text_storage,
  empty_payload, utf8_text,
  nul_text, control_text,
  created_stamp, task_status,
  future_created, created_order
  and created_parent facets stay
  clean;
- doctor repairs nothing: the
  NULL row survives, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db58-doctor-null-created.db'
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
cli('agent', 'db-58', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-58',
    'wire null created guard')
cli('post', 'lab', 'db-58', 'hello stamp')

out = cli('doctor').stdout
assert ('doctor: null_created agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'null_created_problems=0') in out, out
assert 'doctor: healthy' in out, out

# A foreign NULL-created message:
# every other facet stays clean;
# pre-db-58 doctor read this
# healthy.
con = sqlite3.connect(DB)
con.execute(
    'UPDATE messages SET created=NULL'
    ' WHERE id=1')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    ' WHERE created IS NULL'
).fetchone()[0]
assert n == 1, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: null_created agents=clean '
        'rooms=clean tasks=clean '
        'messages=wrong '
        'null_created_problems=1') in r.stdout, \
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
assert 'created_parent_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: NULL
# row survives, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    ' WHERE created IS NULL'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db58-doctor-null-created-cli-ok')
