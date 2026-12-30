#!/usr/bin/env python3
"""db-64: doctor wiring of the
noncharacter-text guard.

Earlier text facets pass a
Unicode noncharacter: U+FDD0 in
an agent name, U+FFFE in a room
topic, U+1FFFF in a task and
U+10FFFF in a message body are
stored as text (db-48),
non-empty (db-49), valid UTF-8
(db-50), NUL-free (db-51),
C0/DEL-free (db-52), C1-free
(db-61), bidi-free (db-62) and
Tags-free (db-63), while
unique, notnull, declaration,
integrity, FK and orphan facets
all pass -- yet the stored text
holds code points no reader can
render or type back. Doctor now
reports the noncharacter-text
guard beside the others and
folds it into its exit status:

- a CLI-created database
  reports noncharacter_text all
  clean, noncharacter_text_
  problems=0, healthy, exit 0; a
  NULL reply_to opener (the
  legacy spelling db-13 pins
  healthy) keeps it healthy;
- foreign noncharacter rows
  flip doctor to unhealthy, exit
  nonzero, all four wrong,
  noncharacter_text_problems=4,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text, nul_text,
  control_text, c1_text,
  bidi_text and tag_text facets
  stay clean;
- doctor repairs nothing: the
  noncharacter rows survive, a
  repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db64-doctor-noncharacter-text.db'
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
cli('agent', 'db-64', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-64',
    'wire noncharacter text guard')
cli('post', 'lab', 'db-64', 'hello noncharacter')

out = cli('doctor').stdout
assert ('doctor: noncharacter_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'noncharacter_text_problems=0') in out, out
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
assert 'noncharacter_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign noncharacter rows:
# every value is stored as text,
# non-empty, valid UTF-8,
# NUL-free, C0/DEL-free, C1-free,
# bidi-free and Tags-free, so
# every other facet stays clean;
# pre-db-64 doctor read healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(64976),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('nonchar-topic',char(65534)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(131071))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(1114111))")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 2, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: noncharacter_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'noncharacter_text_problems=4') in r.stdout, \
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
assert 'c1_text_problems=0' in r.stdout, r.stdout
assert 'bidi_text_problems=0' in r.stdout, r.stdout
assert 'tag_text_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# noncharacter rows survive,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(1114111)"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db64-doctor-noncharacter-text-cli-ok')
