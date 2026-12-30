#!/usr/bin/env python3
"""db-48: doctor wiring of the
text-storage guard.

db.c declares eleven canonical
TEXT columns and binds text into
every one, but the tables are not
STRICT (db-26 keeps them that
way), so a BLOB bound by a foreign
writer is stored as a blob in a
TEXT column, unconverted. No guard
doctor already reports reads
stored values' types: declaration
guards are satisfied by a blob
(not NULL, distinct), integrity
and FK checks pass, the orphan
audit joins on integer ids, the
encoding guard reads the database
pragma, and db-47 reads id values
only. Doctor now reports the
text-storage guard beside the
others and folds it into its exit
status:

- a CLI-created database reports
  text_storage all clean,
  text_storage_problems=0, healthy,
  exit 0;
- blob agent name, room topic,
  task status and message body flip
  doctor to unhealthy, exit
  nonzero, all four wrong,
  text_storage_problems=4, while
  integrity, FK, orphans, table,
  strict and nonpositive_id facets
  stay clean;
- doctor repairs nothing: the blob
  rows survive as blobs, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db48-doctor-text-storage.db'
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
cli('agent', 'db-48', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-48',
    'wire text storage guard')
cli('post', 'lab', 'db-48', 'hello')

out = cli('doctor').stdout
assert ('doctor: text_storage agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'text_storage_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Blob rows a foreign writer can
# land: ids and references stay
# exact, so every other facet stays
# clean; pre-db-48 doctor read this
# healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES(x'fffe','foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('blob-room',x'00ff')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task,'
    "status) VALUES(1,1,'blob task',x'ff')")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,x'feff')")
con.commit()
kinds = [row[0] for row in con.execute(
    'SELECT typeof(name) FROM agents'
    ' ORDER BY id')]
assert kinds == ['text', 'blob'], kinds
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: text_storage agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'text_storage_problems=4') in r.stdout, \
    r.stdout
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'strict_problems=0' in r.stdout, r.stdout
assert 'nonpositive_id_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: blob rows
# survive as blobs, repeat agrees
# byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE typeof(body)='blob'").fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db48-doctor-text-storage-cli-ok')
