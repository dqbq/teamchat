#!/usr/bin/env python3
"""db-47: doctor wiring of the
nonpositive-id guard.

db.c declares agents/rooms/tasks/
messages ids plain INTEGER PRIMARY
KEY, so every write this binary
makes auto-assigns a positive id,
reply_to 0 stays the no-parent
sentinel and the room cursor
starts at 0. But the column still
accepts an explicitly inserted 0
or negative id from a foreign
writer, and no guard doctor
already reports reads id values:
schema guards read declarations,
integrity/FK checks pass when a
non-positive parent exists, and
the orphan audit joins on the id,
so rows referencing room 0 or
agent -1 join clean. Doctor now
reports the nonpositive-id guard
beside the others and folds it
into its exit status:

- a CLI-created database reports
  nonpositive_ids all clean,
  nonpositive_id_problems=0,
  healthy, exit 0;
- ghost rows under agent -1,
  room 0, task -2 and message 0
  flip doctor to unhealthy, exit
  nonzero, all four wrong,
  nonpositive_id_problems=4, while
  integrity, FK, orphans, table,
  fk and extra_default facets stay
  clean;
- doctor repairs nothing: the
  ghost rows survive, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db47-doctor-nonpositive-id.db'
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
cli('agent', 'db-47', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-47',
    'wire nonpositive id guard')
cli('post', 'lab', 'db-47', 'hello')

out = cli('doctor').stdout
assert ('doctor: nonpositive_ids agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'nonpositive_id_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Ghost rows a foreign writer can
# land: parents exist under the
# non-positive ids, so FK and
# orphan joins hit and every other
# facet stays exact; pre-db-47
# doctor read this healthy.
con = sqlite3.connect(DB)
con.execute(
    "INSERT INTO agents(id,name,role)"
    " VALUES(-1,'ghost','foreign')")
con.execute(
    "INSERT INTO rooms(id,name,topic)"
    " VALUES(0,'ghost-room','foreign')")
con.execute('INSERT INTO members VALUES(0,-1)')
con.execute(
    'INSERT INTO tasks(id,room_id,agent_id,task)'
    " VALUES(-2,0,-1,'ghost task')")
con.execute(
    'INSERT INTO messages(id,room_id,agent_id,'
    "body) VALUES(0,0,-1,'ghost message')")
con.commit()
ids = [row[0] for row in con.execute(
    'SELECT id FROM agents ORDER BY id')]
assert ids == [-1, 1], ids
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: nonpositive_ids agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'nonpositive_id_problems=4') in r.stdout, \
    r.stdout
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'extra_default_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: ghost
# rows survive, repeat agrees byte
# for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    ' WHERE id<=0').fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db47-doctor-nonpositive-id-cli-ok')
