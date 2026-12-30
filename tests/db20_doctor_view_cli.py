#!/usr/bin/env python3
"""db-20: doctor wiring of the view guard.

db.c creates no views, and every guard doctor already
reports checks one declared facet (tables, indexes, unique,
fk, notnull, defaults, pragmas, triggers, extra indexes),
so a hand-added persistent view over the canonical tables
passed them all -- doctor called such a database healthy
with nothing naming the cause. Doctor now reports the view
guard beside the others and folds it into its exit status:

- a CLI-created database reports views count=0,
  view_problems=0, healthy, exit 0;
- a message_feed view re-exporting messages.body (the
  exact shape CREATE TABLE IF NOT EXISTS keeps forever)
  flips doctor to unhealthy, exit nonzero, count=1,
  view_problems=1 -- and the view really does expose the
  bodies to anyone who can query the file;
- doctor repairs nothing: the view survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db20-doctor-view.db'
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
cli('agent', 'db-20', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-20', 'wire view guard into doctor')
cli('post', 'lab', 'db-20', 'hello')

out = cli('doctor').stdout
assert 'doctor: views count=0 view_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Hand-added view: every declared facet stays exact, so
# pre-db-20 doctor read this database healthy.
con = sqlite3.connect(DB)
con.execute(
    "CREATE VIEW message_feed AS SELECT id, body FROM messages")
con.commit()

# The view is live, not theoretical: bodies read back
# through an object db.c never created.
bodies = [row[0] for row in con.execute(
    "SELECT body FROM message_feed ORDER BY id")]
assert bodies == ['hello'], bodies
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'doctor: views count=1 view_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: view survives, repeat agrees.
con = sqlite3.connect(DB)
names = [row[0] for row in con.execute(
    "SELECT name FROM sqlite_master WHERE type='view'")]
assert names == ['message_feed'], names
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db20-doctor-view-cli-ok')
