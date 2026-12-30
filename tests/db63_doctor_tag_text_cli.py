#!/usr/bin/env python3
"""db-63: doctor wiring of the
tag-text guard.

Earlier text facets pass a
Unicode Tags character
U+E0000..U+E007F: tag letter A
in an agent name, LANGUAGE TAG
in a room topic, CANCEL TAG in
a task and unassigned U+E0000
in a message body are stored as
text (db-48), non-empty
(db-49), valid UTF-8 (db-50),
NUL-free (db-51), C0/DEL-free
(db-52), C1-free (db-61) and
bidi-free (db-62), while
unique, notnull, declaration,
integrity, FK and orphan facets
all pass -- yet the stored text
hides an invisible second
message. Doctor now reports the
tag-text guard beside the
others and folds it into its
exit status:

- a CLI-created database
  reports tag_text all clean,
  tag_text_problems=0, healthy,
  exit 0; a NULL reply_to opener
  (the legacy spelling db-13
  pins healthy) keeps it
  healthy;
- foreign tag rows flip doctor
  to unhealthy, exit nonzero,
  all four wrong,
  tag_text_problems=4, while
  integrity, FK, orphans, table,
  notnull, unique, text_storage,
  empty_payload, utf8_text,
  nul_text, control_text,
  c1_text and bidi_text facets
  stay clean;
- doctor repairs nothing: the
  tag rows survive, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db63-doctor-tag-text.db'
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
cli('agent', 'db-63', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-63',
    'wire tag text guard')
cli('post', 'lab', 'db-63', 'hello tag')

out = cli('doctor').stdout
assert ('doctor: tag_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'tag_text_problems=0') in out, out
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
assert 'tag_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign tag rows: every value
# is stored as text, non-empty,
# valid UTF-8, NUL-free,
# C0/DEL-free, C1-free and
# bidi-free, so every other
# facet stays clean; pre-db-63
# doctor read healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(917569),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('tag-topic',char(917505)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(917631))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(917504))")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 2, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: tag_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'tag_text_problems=4') in r.stdout, \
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
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: tag
# rows survive, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(917504)"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db63-doctor-tag-text-cli-ok')
