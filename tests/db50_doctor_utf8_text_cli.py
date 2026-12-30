#!/usr/bin/env python3
"""db-50: doctor wiring of the
utf8-text guard.

SQLite never validates the
bytes of a TEXT value, so a
foreign writer can store
CAST(x'ff' AS TEXT), a UTF-16
surrogate, an overlong form or
a code point past U+10FFFF and
typeof still reports 'text':
db-48 (storage class), db-49
(col=''), the declaration
guards and the integrity/FK/
orphan facets all pass, while
readers emit bytes that are not
the UTF-8 the encoding pragma
(db-34) promises. Doctor now
reports the utf8-text guard
beside the others and folds it
into its exit status:

- a CLI-created database with a
  valid multibyte body reports
  utf8_text all clean,
  utf8_text_problems=0, healthy,
  exit 0;
- invalid agent name, room
  topic, task status and message
  body flip doctor to unhealthy,
  exit nonzero, all four wrong,
  utf8_text_problems=4, while
  integrity, FK, orphans, table,
  notnull, unique, text_storage
  and empty_payload facets stay
  clean;
- doctor repairs nothing: the
  invalid rows survive, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db50-doctor-utf8-text.db'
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
cli('agent', 'db-50', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-50',
    'wire utf8 text guard')
cli('post', 'lab', 'db-50', 'হ্যালো')

out = cli('doctor').stdout
assert ('doctor: utf8_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'utf8_text_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Invalid rows a foreign writer
# can land: ids and references
# stay exact and every value is
# stored as text, so every other
# facet stays clean; pre-db-50
# doctor read this healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES(CAST(x'ff' AS TEXT),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('bad-topic',"
    "CAST(x'eda080' AS TEXT))")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task,'
    'status) VALUES(1,1,'
    "'bad status',CAST(x'c0af' AS TEXT))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    'body) VALUES(1,1,'
    "CAST(x'f4908080' AS TEXT))")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 2, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: utf8_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'utf8_text_problems=4') in r.stdout, \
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
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: invalid
# rows survive, repeat agrees byte
# for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body=CAST(x'f4908080' AS TEXT)"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db50-doctor-utf8-text-cli-ok')
