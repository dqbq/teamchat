#!/usr/bin/env python3
"""db-53: doctor wiring of the
created-stamp guard.

db.c declares created TEXT
DEFAULT CURRENT_TIMESTAMP on
agents/rooms/tasks/messages and
no write edge sets one, so every
stored stamp is the SQLite UTC
form "YYYY-MM-DD HH:MM:SS", the
exact shape message_time accepts.
A foreign writer can still store
'2026-02-29 12:00:00' or
'not-a-time': typeof reports
'text' (db-48), it is not ''
(db-49), it is valid UTF-8
(db-50), holds no NUL (db-51)
and no control (db-52), while
unique, notnull, declaration,
integrity, FK and orphan facets
all pass. Readers that parse the
stamp reject the row. Doctor now
reports the created-stamp guard
beside the others and folds it
into its exit status:

- a CLI-created database reports
  created_stamp all clean,
  created_stamp_problems=0,
  healthy, exit 0;
- impossible leap day, free
  text, ISO T/Z form and hour 24
  stamps flip doctor to
  unhealthy, exit nonzero, all
  four wrong,
  created_stamp_problems=4,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text, nul_text and
  control_text facets stay
  clean;
- doctor repairs nothing: the
  bad-stamp rows survive, a
  repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db53-doctor-created-stamp.db'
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
cli('agent', 'db-53', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-53',
    'wire created stamp guard')
cli('post', 'lab', 'db-53', 'hello stamp')

out = cli('doctor').stdout
assert ('doctor: created_stamp agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'created_stamp_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Bad-stamp rows a foreign writer
# can land: ids and references
# stay exact and every value is
# stored as text, non-empty,
# valid UTF-8, NUL- and
# control-free, so every other
# facet stays clean; pre-db-53
# doctor read this healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role,created)'
    " VALUES('alice','foreign',"
    "'2026-02-29 12:00:00')")
con.execute(
    'INSERT INTO rooms(name,topic,created)'
    " VALUES('no-time','topic','not-a-time')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task,'
    "created) VALUES(1,1,'iso stamp',"
    "'2026-01-01T00:00:00Z')")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body,created) VALUES(1,1,'x',"
    "'2026-01-01 24:00:00')")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(created)='text'").fetchone()[0]
assert n == 2, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: created_stamp agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'created_stamp_problems=4') in r.stdout, \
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
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# bad-stamp rows survive, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE created='2026-01-01 24:00:00'"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db53-doctor-created-stamp-cli-ok')
