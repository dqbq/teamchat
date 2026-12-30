#!/usr/bin/env python3
"""db-60: doctor wiring of the
null-reference guard.

Every write edge refuses a
non-positive room/agent id, so
a stored NULL room_id/agent_id
in members, tasks or messages
is foreign even though the
references are declared
nullable and a NULL foreign
key is exempt from
foreign_key_check. The orphan
audit counts such a row only
conflated with a dangling
reference under missing_room /
missing_agent; no doctor line
named the stored NULL itself.
Doctor now reports the
null-reference guard beside
the others and folds it into
its exit status:

- a CLI-created database
  reports null_reference clean,
  null_reference_problems=0,
  healthy, exit 0; a NULL
  reply_to opener (the legacy
  spelling db-13 pins healthy)
  keeps it healthy;
- a foreign NULL-room message
  flips doctor to unhealthy,
  exit nonzero, messages_room
  wrong, null_reference_
  problems=1, while integrity,
  FK (NULL is exempt), table,
  notnull, unique, default,
  null_created and null_default
  facets stay clean and the
  orphan count names the same
  row only as missing_room;
- doctor repairs nothing: the
  NULL row survives, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db60-doctor-null-reference.db'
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
cli('agent', 'db-60', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-60',
    'wire null reference guard')
cli('post', 'lab', 'db-60', 'hello reference')

out = cli('doctor').stdout
assert ('doctor: null_reference members_room=clean '
        'members_agent=clean tasks_room=clean '
        'tasks_agent=clean messages_room=clean '
        'messages_agent=clean '
        'null_reference_problems=0') in out, out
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
assert 'null_reference_problems=0' in out, out
assert 'doctor: healthy' in out, out

# A foreign NULL-room message:
# FK stays clean (NULL exempt),
# orphans conflates it as
# missing_room; pre-db-60 no
# line named the stored NULL.
con = sqlite3.connect(DB)
con.execute(
    'UPDATE messages SET room_id=NULL'
    ' WHERE id=1')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    ' WHERE room_id IS NULL'
).fetchone()[0]
assert n == 1, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: null_reference members_room=clean '
        'members_agent=clean tasks_room=clean '
        'tasks_agent=clean messages_room=wrong '
        'messages_agent=clean '
        'null_reference_problems=1') in r.stdout, \
    r.stdout
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'messages_missing_room=1' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'default_problems=0' in r.stdout, r.stdout
assert 'null_created_problems=0' in r.stdout, r.stdout
assert 'null_default_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: NULL
# row survives, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    ' WHERE room_id IS NULL'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db60-doctor-null-reference-cli-ok')
