#!/usr/bin/env python3
"""db-65: doctor wiring of the
private-use-text guard.

Earlier text facets pass a
Unicode private-use code point:
U+E000 in an agent name,
U+F0000 in a room topic,
U+100000 in a task and
U+10FFFD in a message body are
stored as text (db-48),
non-empty (db-49), valid UTF-8
(db-50), NUL-free (db-51),
C0/DEL-free (db-52), C1-free
(db-61), bidi-free (db-62),
Tags-free (db-63) and
noncharacter-free (db-64),
while unique, notnull,
declaration, integrity, FK and
orphan facets all pass -- yet
the stored text holds code
points with no standard meaning
any reader can render or type
back. Doctor now reports the
private-use-text guard beside
the others and folds it into
its exit status:

- a CLI-created database
  reports private_use_text all
  clean, private_use_text_
  problems=0, healthy, exit 0; a
  NULL reply_to opener (the
  legacy spelling db-13 pins
  healthy) keeps it healthy, and
  neighbour code points U+D7FF,
  U+F900, U+FFFC, variation
  selector U+E0100 and an emoji
  in a foreign agent role stay
  healthy;
- foreign private-use rows
  flip doctor to unhealthy, exit
  nonzero, all four wrong,
  private_use_text_problems=4,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text, nul_text,
  control_text, c1_text,
  bidi_text, tag_text and
  noncharacter_text facets stay
  clean;
- doctor repairs nothing: the
  private-use rows survive, a
  repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db65-doctor-private-use-text.db'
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
cli('agent', 'db-65', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-65',
    'wire private use text guard')
cli('post', 'lab', 'db-65', 'hello private use')

out = cli('doctor').stdout
assert ('doctor: private_use_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'private_use_text_problems=0') in out, out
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
assert 'private_use_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Neighbours stay clean: U+D7FF
# below the BMP range, U+F900
# past it, U+FFFC, variation
# selector U+E0100 and an emoji
# are ordinary text to every
# facet, doctor included.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('neighbour','x'||char(55295)"
    '||char(63744)||char(65532)'
    '||char(917760)||char(128512))')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'private_use_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign private-use rows:
# every value is stored as text,
# non-empty, valid UTF-8,
# NUL-free, C0/DEL-free, C1-free,
# bidi-free, Tags-free and
# noncharacter-free, so
# every other facet stays clean;
# pre-db-65 doctor read healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(57344),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('pua-topic',char(983040)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(1048576))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(1114109))")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 3, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: private_use_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'private_use_text_problems=4') in r.stdout, \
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
assert 'noncharacter_text_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# private-use rows survive,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(1114109)"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db65-doctor-private-use-text-cli-ok')
