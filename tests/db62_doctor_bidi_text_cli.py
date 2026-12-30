#!/usr/bin/env python3
"""db-62: doctor wiring of the
bidi-text guard.

Earlier text facets pass a bidi
embedding/override/isolate
control U+202A..U+202E and
U+2066..U+2069: RLO U+202E in
an agent name, LRI U+2066 in a
room topic, LRE U+202A in a
task and PDI U+2069 in a
message body are stored as
text (db-48), non-empty
(db-49), valid UTF-8 (db-50),
NUL-free (db-51), C0/DEL-free
(db-52) and C1-free (db-61),
while unique, notnull,
declaration, integrity, FK and
orphan facets all pass -- yet
the stored name reorders itself
on screen (Trojan Source).
Doctor now reports the
bidi-text guard beside the
others and folds it into its
exit status:

- a CLI-created database
  reports bidi_text all clean,
  bidi_text_problems=0, healthy,
  exit 0; a NULL reply_to opener
  (the legacy spelling db-13
  pins healthy) keeps it
  healthy;
- foreign bidi rows flip doctor
  to unhealthy, exit nonzero,
  all four wrong,
  bidi_text_problems=4, while
  integrity, FK, orphans, table,
  notnull, unique, text_storage,
  empty_payload, utf8_text,
  nul_text, control_text and
  bidi_text facets stay clean;
- doctor repairs nothing: the
  bidi rows survive, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db62-doctor-bidi-text.db'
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
cli('agent', 'db-62', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-62',
    'wire bidi text guard')
cli('post', 'lab', 'db-62', 'hello bidi')

out = cli('doctor').stdout
assert ('doctor: bidi_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'bidi_text_problems=0') in out, out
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
assert 'bidi_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign bidi rows: every value
# is stored as text, non-empty,
# valid UTF-8, NUL-free and
# C0/DEL-free and C1-free, so
# every other facet stays clean;
# pre-db-62 doctor read healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(8238)||'ecila','foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('lri-topic',char(8294)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(8234))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(8297))")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 2, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: bidi_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'bidi_text_problems=4') in r.stdout, \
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
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: bidi
# rows survive, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(8297)"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db62-doctor-bidi-text-cli-ok')
