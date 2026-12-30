#!/usr/bin/env python3
"""db-21: doctor wiring of the extra-table guard.

db.c creates exactly five tables, and the table guard
proves those five exact, but no guard doctor already
reports counts a sixth persistent table -- a shadow copy
of messages passed them all, and doctor called such a
database healthy with nothing naming the cause. Doctor
now reports the extra-table guard beside the others and
folds it into its exit status:

- a CLI-created database reports extra_tables count=0,
  extra_table_problems=0, healthy, exit 0;
- a message_shadow table holding copied bodies (kept
  forever; nothing in the open path drops it) flips
  doctor to unhealthy, exit nonzero, count=1,
  extra_table_problems=1 -- and the copied bodies really
  do read back from the object db.c never created;
- doctor repairs nothing: the table survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db21-doctor-extra-table.db'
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
        assert r.returncode == 0, (args, r.returncode, r.stdout, r.stderr)
    return r


cli('init')
cli('agent', 'db-21', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-21', 'wire extra-table guard into doctor')
cli('post', 'lab', 'db-21', 'hello')

out = cli('doctor').stdout
assert 'doctor: extra_tables count=0 extra_table_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Hand-added sixth table: every declared facet stays
# exact, so pre-db-21 doctor read this database healthy.
con = sqlite3.connect(DB)
con.execute(
    "CREATE TABLE message_shadow AS SELECT id, body FROM messages")
con.commit()

# The copy is live, not theoretical: bodies read back
# through an object db.c never created.
bodies = [row[0] for row in con.execute(
    "SELECT body FROM message_shadow ORDER BY id")]
assert bodies == ['hello'], bodies
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'doctor: extra_tables count=1 extra_table_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: table survives, repeat agrees.
con = sqlite3.connect(DB)
names = [row[0] for row in con.execute(
    "SELECT name FROM sqlite_master WHERE type='table'"
    " AND name='message_shadow'")]
assert names == ['message_shadow'], names
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db21-doctor-extra-table-cli-ok')
