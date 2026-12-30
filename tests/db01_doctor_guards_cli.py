#!/usr/bin/env python3
"""db-01: doctor wiring of the index + pragma guards.

src/db/index_guard.c and src/db/pragma_guard.c were module-tested
only, so `teamchat doctor` could call a database healthy while a
required index was a wrong-column impostor (db.c's CREATE INDEX
IF NOT EXISTS keeps a same-named wrong index forever) or while
the shipped connection ran weaker pragmas than db.c intends.
Doctor now reports both guards and folds them into its exit
verdict. This guard seeds its own database through the CLI and
pins:

- a healthy database reports all three indexes present,
  index_problems=0, journal_mode=wal, busy_timeout_ms=5000,
  foreign_keys=1, pragma_problems=0, healthy, exit 0;
- a dropped index self-heals on open (db.c recreates it), so
  doctor honestly reports present/healthy and the index is back;
- a wrong-column index under the required name flips doctor to
  unhealthy, exit nonzero, messages_room=wrong,
  index_problems=1 -- and doctor repairs nothing: the impostor
  is still there afterwards, repeat run agrees.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db01-doctor-guards.db'
for suf in ('', '-wal', '-shm'):
    try:
        os.remove(DB + suf)
    except FileNotFoundError:
        pass
env = dict(os.environ, TEAMCHAT_DB=DB)


def cli(*args, ok=True):
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode, r.stdout, r.stderr)
    return r


def index_sql(name):
    con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
    try:
        row = con.execute(
            "SELECT sql FROM sqlite_master WHERE type='index' "
            "AND name=?", (name,)).fetchone()
        return row[0] if row else None
    finally:
        con.close()


cli('init')
cli('agent', 'db-01', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-01', 'wire doctor guards')
cli('post', 'lab', 'db-01', 'hello')

out = cli('doctor').stdout
assert 'doctor: indexes messages_room=present tasks_room=present ' \
       'members_agent=present index_problems=0' in out, out
assert 'journal_mode=wal' in out, out
assert 'busy_timeout_ms=5000' in out, out
assert 'foreign_keys=1' in out, out
assert 'pragma_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Dropped index: db.c recreates it on the next open, doctor
# reports the truth (present) and the index really is back.
con = sqlite3.connect(DB)
con.execute('DROP INDEX idx_tasks_room')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'tasks_room=present' in out and 'index_problems=0' in out, out
assert 'doctor: healthy' in out, out
assert index_sql('idx_tasks_room') is not None

# Wrong-column impostor under the required name: CREATE INDEX
# IF NOT EXISTS keeps it, so only the guard can see it.
con = sqlite3.connect(DB)
con.execute('DROP INDEX idx_messages_room')
con.execute('CREATE INDEX idx_messages_room ON messages(agent_id)')
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'messages_room=wrong' in r.stdout, r.stdout
assert 'index_problems=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# The data itself is still sound -- only the index verdict flips.
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout

# Doctor repairs nothing: impostor untouched, repeat agrees.
assert 'agent_id' in index_sql('idx_messages_room')
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db01-doctor-guards-cli-ok')
