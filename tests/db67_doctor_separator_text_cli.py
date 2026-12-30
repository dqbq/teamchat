#!/usr/bin/env python3
"""db-67: doctor wiring of the
separator-text guard.

Earlier text facets pass a line
or paragraph separator: U+2028
in an agent name, U+2029 in a
room topic, U+2028 in a task
and both in a message body are
stored as text (db-48),
non-empty (db-49), valid UTF-8
(db-50), NUL-free (db-51),
C0/DEL-free (db-52), C1-free
(db-61), bidi-free (db-62),
Tags-free (db-63),
noncharacter-free (db-64),
private-use-free (db-65) and
zero-width-free (db-66) -- yet
every reader here is line
oriented, so the stored break
forges a second line no reader
can see coming or type back.
Doctor now reports the
separator-text guard beside
the others, folded into exit:

- a CLI-created database
  reports separator_text all
  clean, separator_text_
  problems=0, healthy, exit 0; a
  NULL reply_to opener (the
  legacy spelling db-13 pins
  healthy) keeps it healthy, and
  neighbour code points U+2027,
  U+202F, U+00A0 and an emoji
  in a foreign agent role stay
  healthy;
- foreign separator rows flip
  doctor to unhealthy, exit
  nonzero, all four wrong,
  separator_text_problems=4,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text, nul_text,
  control_text, c1_text,
  bidi_text, tag_text,
  noncharacter_text,
  private_use_text and
  zero_width_text facets stay
  clean;
- doctor repairs nothing: the
  separator rows survive, a
  repeat doctor run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db67-doctor-separator-text.db'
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
cli('agent', 'db-67', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-67',
    'wire separator text guard')
cli('post', 'lab', 'db-67', 'hello separator')

out = cli('doctor').stdout
assert ('doctor: separator_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'separator_text_problems=0') in out, out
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
assert 'separator_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Neighbours stay clean: U+2027
# hyphenation point, U+202F
# narrow no-break space, U+00A0
# no-break space and an emoji
# are ordinary text to every
# facet, doctor included.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('neighbour','x'||char(8231)"
    '||char(8239)||char(160)'
    '||char(128512))')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'separator_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign separator rows:
# every other facet stays clean;
# pre-db-67 doctor read healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(8232),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('sep-topic',char(8233)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(8232))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(8232)"
    '||char(8233))')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 3, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: separator_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'separator_text_problems=4') in r.stdout, \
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
assert 'zero_width_text_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# separator rows survive,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(8232)"
    '||char(8233)'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db67-doctor-separator-text-cli-ok')
