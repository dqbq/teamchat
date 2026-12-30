#!/usr/bin/env python3
"""Corrupt-database refusal guard (test-02).

db-02's user_version guard refuses a database written by a newer
schema, but a file that is not a database at all was unpinned.
tc_db_open reads PRAGMA user_version before any journal/schema
write, so a garbage or truncated file must be refused truthfully:

  1. garbage bytes: init/read/doctor exit nonzero, no hang, and
     the file is byte-for-byte unmutated afterwards (never
     silently wiped or recreated as a fresh database);
  2. a truncated valid database: same refusal, same no-mutation;
  3. negative control: a valid database still opens, proving the
     refusal is corruption-specific, not a broken open path.
"""
import hashlib
import os
import sqlite3
import subprocess


def clean(path):
    for suffix in ('', '-wal', '-shm'):
        try:
            os.remove(path + suffix)
        except FileNotFoundError:
            pass


def cli(db, *args):
    env = dict(os.environ, TEAMCHAT_DB=db)
    return subprocess.run(['./teamchat', *args], env=env,
                          capture_output=True, text=True, timeout=10)


def digest(path):
    with open(path, 'rb') as f:
        return hashlib.sha256(f.read()).hexdigest()


def refused_unmutated(db, label):
    before = digest(db)
    for args in (('init',), ('read', 'lab'), ('doctor',)):
        out = cli(db, *args)
        assert out.returncode != 0, (label, args, out.stdout, out.stderr)
        assert 'database ready' not in out.stdout, (label, args, out.stdout)
    assert digest(db) == before, (label, 'corrupt file was mutated')
    print(f'corrupt-db-{label}-refused-ok')


# --- 1. Garbage bytes are not a database ---------------------------
db = '/tmp/teamchat-corrupt-garbage.db'
clean(db)
with open(db, 'wb') as f:
    f.write(b'this is not sqlite at all\n' * 64)
refused_unmutated(db, 'garbage')

# --- 2. Truncated valid database -----------------------------------
db = '/tmp/teamchat-corrupt-truncated.db'
clean(db)
con = sqlite3.connect(db)
con.execute('CREATE TABLE t(x TEXT)')
con.executemany('INSERT INTO t VALUES (?)',
                [(f'row-{i}-' + 'x' * 200,) for i in range(50)])
con.commit()
con.close()
with open(db, 'r+b') as f:
    f.truncate(64)  # inside the first page: header survives, data gone
refused_unmutated(db, 'truncated')

# --- 3. Negative control: valid DB still opens ---------------------
db = '/tmp/teamchat-corrupt-valid.db'
clean(db)
out = cli(db, 'init')
assert out.returncode == 0, (out.stdout, out.stderr)
assert 'database ready' in out.stdout, out.stdout
print('corrupt-db-valid-control-ok')
print('test02-corrupt-db-ok')
