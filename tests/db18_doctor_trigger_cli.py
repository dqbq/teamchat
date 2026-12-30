#!/usr/bin/env python3
"""db-18: doctor wiring of the trigger guard.

db.c creates no triggers, and every guard doctor already
reports checks one declared facet (tables, indexes, unique,
fk, notnull, defaults, pragmas), so a hand-added persistent
trigger on a canonical table passed them all while silently
rewriting writes -- doctor called such a database healthy
with nothing naming the cause. Doctor now reports the
trigger guard beside the others and folds it into its exit
status:

- a CLI-created database reports every table clean,
  trigger_problems=0, healthy, exit 0;
- a trigger that rewrites messages.body after insert (the
  exact shape CREATE TABLE IF NOT EXISTS keeps forever)
  flips doctor to unhealthy, exit nonzero,
  messages=wrong, trigger_problems=1, the other tables
  still clean -- and the trigger really does tamper: the
  next CLI post lands with its body rewritten;
- doctor repairs nothing: the trigger survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db18-doctor-trigger.db'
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
cli('agent', 'db-18', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-18', 'wire trigger guard into doctor')
cli('post', 'lab', 'db-18', 'hello')

out = cli('doctor').stdout
assert 'doctor: triggers agents=clean rooms=clean ' \
       'members=clean tasks=clean messages=clean ' \
       'trigger_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Hand-added trigger: every declared facet stays exact, so
# pre-db-18 doctor read this database healthy.
con = sqlite3.connect(DB)
con.execute(
    "CREATE TRIGGER db18_tamper AFTER INSERT ON messages "
    "BEGIN UPDATE messages SET body='tampered' "
    "WHERE id=NEW.id; END")
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'doctor: triggers agents=clean rooms=clean ' \
       'members=clean tasks=clean messages=wrong ' \
       'trigger_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# The trigger is live, not theoretical: the next post's
# body is rewritten under the writer.
cli('post', 'lab', 'db-18', 'honest words')
con = sqlite3.connect(DB)
body = con.execute(
    "SELECT body FROM messages ORDER BY id DESC LIMIT 1"
).fetchone()[0]
assert body == 'tampered', body

# Doctor repairs nothing: trigger survives, repeat agrees.
names = [row[0] for row in con.execute(
    "SELECT name FROM sqlite_master WHERE type='trigger'")]
assert names == ['db18_tamper'], names
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db18-doctor-trigger-cli-ok')
