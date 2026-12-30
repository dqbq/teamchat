#!/usr/bin/env python3
"""db-49: doctor wiring of the
empty-payload guard.

The facade (bad_name) and the
HTTP endpoint refuse an empty
agents.name, rooms.name,
tasks.task and messages.body,
but '' satisfies every guard
doctor already reports: it is
not NULL, it is a distinct
UNIQUE value, it is stored as
text (db-48), and ids and
references around it stay exact,
so integrity, FK and orphan
facets pass. Doctor now reports
the empty-payload guard beside
the others and folds it into
its exit status:

- a CLI-created database reports
  empty_payloads all clean,
  empty_payload_problems=0,
  healthy, exit 0;
- empty agent name, room name,
  task and message body flip
  doctor to unhealthy, exit
  nonzero, all four wrong,
  empty_payload_problems=4, while
  integrity, FK, orphans, table,
  notnull, unique and
  text_storage facets stay clean;
- doctor repairs nothing: the
  empty rows survive, a repeat
  doctor run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db49-doctor-empty-payload.db'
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
cli('agent', 'db-49', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-49',
    'wire empty payload guard')
cli('post', 'lab', 'db-49', 'hello')

out = cli('doctor').stdout
assert ('doctor: empty_payloads agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'empty_payload_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Empty rows a foreign writer can
# land: ids and references stay
# exact, so every other facet stays
# clean; pre-db-49 doctor read this
# healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('','foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('','empty room')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'')")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'')")
con.commit()
names = [row[0] for row in con.execute(
    'SELECT name FROM agents ORDER BY id')]
assert names == ['db-49', ''], names
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: empty_payloads agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'empty_payload_problems=4') in r.stdout, \
    r.stdout
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'text_storage_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: empty
# rows survive, repeat agrees byte
# for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body=''").fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db49-doctor-empty-payload-cli-ok')
