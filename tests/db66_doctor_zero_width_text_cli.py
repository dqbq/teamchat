#!/usr/bin/env python3
"""db-66: doctor wiring of the
zero-width-text guard.

Earlier text facets pass a
zero-width format character:
U+200B in an agent name,
U+2060 in a room topic,
U+FEFF in a task and all
three in a message body are
stored as text (db-48),
non-empty (db-49), valid UTF-8
(db-50), NUL-free (db-51),
C0/DEL-free (db-52), C1-free
(db-61), bidi-free (db-62),
Tags-free (db-63),
noncharacter-free (db-64) and
private-use-free (db-65),
while unique, notnull,
declaration, integrity, FK and
orphan facets all pass -- yet
the stored text holds
characters no reader can see
or type back. Doctor now
reports the zero-width-text
guard beside the others and
folds it into its exit status:

- a CLI-created database
  reports zero_width_text all
  clean, zero_width_text_
  problems=0, healthy, exit 0; a
  NULL reply_to opener (the
  legacy spelling db-13 pins
  healthy) keeps it healthy, and
  neighbour code points U+200C,
  U+200D, U+200E, U+200F,
  U+FE0F and an emoji in a
  foreign agent role stay
  healthy;
- foreign zero-width rows
  flip doctor to unhealthy, exit
  nonzero, all four wrong,
  zero_width_text_problems=4,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text, nul_text,
  control_text, c1_text,
  bidi_text, tag_text,
  noncharacter_text and
  private_use_text facets stay
  clean;
- doctor repairs nothing: the
  zero-width rows survive, a
  repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db66-doctor-zero-width-text.db'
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
cli('agent', 'db-66', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-66',
    'wire zero width text guard')
cli('post', 'lab', 'db-66', 'hello zero width')

out = cli('doctor').stdout
assert ('doctor: zero_width_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'zero_width_text_problems=0') in out, out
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
assert 'zero_width_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Neighbours stay clean: ZWNJ,
# ZWJ and the LRM/RLM marks
# (Bangla conjuncts, emoji and
# mixed lines need them), the
# U+FE0F variation selector and
# an emoji are ordinary text to
# every facet, doctor included.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('neighbour','x'||char(8204)"
    '||char(8205)||char(8206)'
    '||char(8207)||char(65039)'
    '||char(128512))')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'zero_width_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign zero-width rows:
# every value is stored as text,
# non-empty, valid UTF-8,
# NUL-free, C0/DEL-free, C1-free,
# bidi-free, Tags-free,
# noncharacter-free and
# private-use-free, so every
# other facet stays clean;
# pre-db-66 doctor read healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(8203),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('zw-topic',char(8288)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(65279))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(8203)"
    '||char(8288)||char(65279))')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 3, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: zero_width_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'zero_width_text_problems=4') in r.stdout, \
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
assert 'private_use_text_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# zero-width rows survive,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(8203)"
    '||char(8288)||char(65279)'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db66-doctor-zero-width-text-cli-ok')
