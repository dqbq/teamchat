#!/usr/bin/env python3
"""db-51: doctor wiring of the
nul-text guard.

SQLite TEXT values may hold
U+0000, so a foreign writer
can store 'alice'||char(0)||'x'
as an agent name: typeof still
reports 'text' (db-48), it is
not '' (db-49) and U+0000 is
valid UTF-8 (db-50), while
unique, notnull, declaration,
integrity, FK and orphan
facets all pass. Every
C-string reader truncates the
value at the NUL, so distinct
stored names collapse to one
visible identity. Doctor now
reports the nul-text guard
beside the others and folds it
into its exit status:

- a CLI-created database
  reports nul_text all clean,
  nul_text_problems=0, healthy,
  exit 0;
- embedded-NUL agent name,
  leading-NUL room topic,
  trailing-NUL task status and
  sole-NUL message body flip
  doctor to unhealthy, exit
  nonzero, all four wrong,
  nul_text_problems=4, while
  integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload
  and utf8_text facets stay
  clean;
- doctor repairs nothing: the
  NUL rows survive, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db51-doctor-nul-text.db'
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
cli('agent', 'db-51', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-51',
    'wire nul text guard')
cli('post', 'lab', 'db-51', 'hello %00 literal')

out = cli('doctor').stdout
assert ('doctor: nul_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'nul_text_problems=0') in out, out
assert 'doctor: healthy' in out, out

# NUL rows a foreign writer can
# land: ids and references stay
# exact and every value is
# stored as text, non-empty and
# valid UTF-8, so every other
# facet stays clean; pre-db-51
# doctor read this healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(0)||'x','foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('nul-topic',char(0)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task,'
    'status) VALUES(1,1,'
    "'nul status','done'||char(0))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    'body) VALUES(1,1,char(0))')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 2, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: nul_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'nul_text_problems=4') in r.stdout, \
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
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: NUL
# rows survive, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    ' WHERE body=char(0)'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db51-doctor-nul-text-cli-ok')
