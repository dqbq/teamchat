#!/usr/bin/env python3
"""db-61: doctor wiring of the
c1-text guard.

db-52 refuses C0/DEL control
bytes, but a C1 control
U+0080..U+009F encodes in UTF-8
as C2 80..C2 9F, so its byte
scan passes both bytes as
ordinary payload: CSI U+009B
(the single-char ESC [) in an
agent name, NEL U+0085 in a
room topic, U+0080 in a task
and U+009F in a message body
are stored as text (db-48),
non-empty (db-49), valid UTF-8
(db-50), NUL-free (db-51) and
C0/DEL-free (db-52), while
unique, notnull, declaration,
integrity, FK and orphan facets
all pass. Doctor now reports
the c1-text guard beside the
others and folds it into its
exit status:

- a CLI-created database
  reports c1_text all clean,
  c1_text_problems=0, healthy,
  exit 0; a NULL reply_to opener
  (the legacy spelling db-13
  pins healthy) keeps it
  healthy;
- foreign C1 rows flip doctor
  to unhealthy, exit nonzero,
  all four wrong,
  c1_text_problems=4, while
  integrity, FK, orphans, table,
  notnull, unique, text_storage,
  empty_payload, utf8_text,
  nul_text and control_text
  facets stay clean;
- doctor repairs nothing: the
  C1 rows survive, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db61-doctor-c1-text.db'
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
cli('agent', 'db-61', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-61',
    'wire c1 text guard')
cli('post', 'lab', 'db-61', 'hello c1')

out = cli('doctor').stdout
assert ('doctor: c1_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'c1_text_problems=0') in out, out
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
assert 'c1_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign C1 rows: every value
# is stored as text, non-empty,
# valid UTF-8, NUL-free and
# C0/DEL-free, so every other
# facet stays clean; pre-db-61
# doctor read this healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(155)||'31m','foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('nel-topic',char(133)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(128))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(159))")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 2, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: c1_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'c1_text_problems=4') in r.stdout, \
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

# Doctor repairs nothing: C1
# rows survive, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(159)"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db61-doctor-c1-text-cli-ok')
