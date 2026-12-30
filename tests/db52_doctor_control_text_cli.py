#!/usr/bin/env python3
"""db-52: doctor wiring of the
control-text guard.

SQLite TEXT values may hold
any code point, so a foreign
writer can store an ESC
sequence as an agent name:
typeof still reports 'text'
(db-48), it is not '' (db-49),
ESC is valid UTF-8 (db-50) and
it holds no NUL (db-51), while
unique, notnull, declaration,
integrity, FK and orphan
facets all pass. Every
terminal, log and room reader
echoes the raw escape bytes.
Doctor now reports the
control-text guard beside the
others and folds it into its
exit status:

- a CLI-created database
  reports control_text all
  clean, control_text_problems
  =0, healthy, exit 0;
- ESC agent name, BEL room
  topic, BS task status and DEL
  message body flip doctor to
  unhealthy, exit nonzero, all
  four wrong,
  control_text_problems=4,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text and nul_text facets
  stay clean;
- doctor repairs nothing: the
  control rows survive, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db52-doctor-control-text.db'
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
cli('agent', 'db-52', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-52',
    'wire control text guard')
cli('post', 'lab', 'db-52', 'hello %1b literal')

out = cli('doctor').stdout
assert ('doctor: control_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'control_text_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Control rows a foreign writer
# can land: ids and references
# stay exact and every value is
# stored as text, non-empty,
# valid UTF-8 and NUL-free, so
# every other facet stays clean;
# pre-db-52 doctor read this
# healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(27)||'[31m','foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('bel-topic',char(7)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task,'
    'status) VALUES(1,1,'
    "'bs status','done'||char(8))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    'body) VALUES(1,1,'
    "'x'||char(127))")
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 2, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: control_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'control_text_problems=4') in r.stdout, \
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
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# control rows survive, repeat
# agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(127)"
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db52-doctor-control-text-cli-ok')
