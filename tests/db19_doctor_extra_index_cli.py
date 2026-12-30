#!/usr/bin/env python3
"""db-19: doctor wiring of the extra-index guard.

The index guard proves the three indexes db.c creates are
present and exact, but no guard audited indexes db.c never
created, so a hand-added UNIQUE index on messages(body)
passed them all while duplicate posts started failing --
doctor called such a database healthy with nothing naming
the cause. Doctor now reports the extra-index guard beside
the others and folds it into its exit status:

- a CLI-created database reports every table clean,
  extra_index_problems=0, healthy, exit 0;
- a UNIQUE index on messages(body) (the exact shape
  CREATE INDEX IF NOT EXISTS keeps forever) flips doctor
  to unhealthy, exit nonzero, messages=wrong,
  extra_index_problems=1, the other tables still clean --
  and the index really does reject: the next CLI post of
  the same body lands nothing (the CLI prints id #-1 for
  the refused insert instead of a real message id);
- doctor repairs nothing: the index survives, a repeat
  doctor run agrees byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db19-doctor-extra-index.db'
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
cli('agent', 'db-19', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-19', 'wire extra-index guard into doctor')
cli('post', 'lab', 'db-19', 'hello team')

out = cli('doctor').stdout
assert 'doctor: extra_indexes agents=clean rooms=clean ' \
       'members=clean tasks=clean messages=clean ' \
       'extra_index_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Hand-added UNIQUE index: every declared facet stays exact,
# so pre-db-19 doctor read this database healthy.
con = sqlite3.connect(DB)
con.execute(
    "CREATE UNIQUE INDEX db19_body_uq ON messages(body)")
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert 'doctor: extra_indexes agents=clean rooms=clean ' \
       'members=clean tasks=clean messages=wrong ' \
       'extra_index_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# The index is live, not theoretical: repeating the same
# body is refused by the UNIQUE index and nothing lands.
dup = cli('post', 'lab', 'db-19', 'hello team', ok=False)
assert '#-1 db-19: hello team' in dup.stdout, dup.stdout
con = sqlite3.connect(DB)
count = con.execute(
    "SELECT COUNT(*) FROM messages WHERE body='hello team'"
).fetchone()[0]
assert count == 1, count

# Doctor repairs nothing: index survives, repeat agrees.
names = [row[0] for row in con.execute(
    "SELECT name FROM sqlite_master WHERE type='index' "
    "AND name='db19_body_uq'")]
assert names == ['db19_body_uq'], names
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db19-doctor-extra-index-cli-ok')
