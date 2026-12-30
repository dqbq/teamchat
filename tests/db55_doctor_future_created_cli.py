#!/usr/bin/env python3
"""db-55: doctor wiring of the
future-created guard.

created is stamped only by the
CURRENT_TIMESTAMP default, so no
stored stamp can lead the clock.
A foreign '9999-12-31 23:59:59'
is calendar-real (db-53), text
(db-48), non-empty (db-49),
valid UTF-8 (db-50), NUL-free
(db-51) and control-free
(db-52), while integrity, FK,
orphans, table, notnull and
unique facets all pass; readers
emit it as a wire time and
created ordering puts the row
last forever. Doctor now
reports the future-created
guard beside the others and
folds it into its exit status:

- a CLI-created database
  reports future_created clean
  on all four tables,
  future_created_problems=0,
  healthy, exit 0;
- a foreign future stamp on a
  message flips doctor to
  unhealthy, exit nonzero,
  messages wrong,
  future_created_problems=1,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text, nul_text,
  control_text, created_stamp
  and task_status facets stay
  clean;
- doctor repairs nothing: the
  future row survives, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db55-doctor-future-created.db'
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
cli('agent', 'db-55', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-55',
    'wire future created guard')
cli('post', 'lab', 'db-55', 'hello future')

out = cli('doctor').stdout
assert ('doctor: future_created agents=clean '
        'rooms=clean tasks=clean messages=clean '
        'future_created_problems=0') in out, out
assert 'doctor: healthy' in out, out

# A foreign future stamp: every
# other facet stays clean;
# pre-db-55 doctor read this
# healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO messages(room_id,agent_id,body,'
    "created) VALUES(1,1,'from tomorrow',"
    "'9999-12-31 23:59:59')")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE created > CURRENT_TIMESTAMP"
).fetchone()[0]
assert n == 1, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: future_created agents=clean '
        'rooms=clean tasks=clean messages=wrong '
        'future_created_problems=1') in r.stdout, \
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
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# future row survives, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE created='9999-12-31 23:59:59'"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db55-doctor-future-created-cli-ok')
