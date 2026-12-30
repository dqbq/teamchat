#!/usr/bin/env python3
"""db-37: doctor wiring of the
default-cache-size guard.

db.c never sets PRAGMA default_cache_size,
so a database it creates keeps SQLite's
default stamp (-2000) -- and no guard
doctor
already reports looks at it: the pragma
guard reads the four per-connection
settings db.c applies at open, the
auto-vacuum, encoding, application-id and
page-size guards read only their own
header fields, and every schema facet
reads tables, indexes or triggers. A file
another tool stamped with a suggested
cache size passed them all, and doctor
called it healthy with nothing naming the
foreign stamp. Doctor now reports the
default-cache-size guard beside the others
and folds it into its exit status:

- a CLI-created database reports
  default_cache_size=-2000,
  default_cache_size_problems=0, healthy,
  exit 0;
- the same schema and rows in a file
  stamped default_cache_size=777 flips
  doctor to unhealthy, exit nonzero,
  default_cache_size=777,
  default_cache_size_problems=1, while the
  pragma and page-size facets stay clean;
- the stamp is live: PRAGMA
  default_cache_size reads 777;
- doctor repairs nothing: the stamp
  survives, a repeat doctor run agrees
  byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db37-doctor-default-cache-size.db'
DBX = '/tmp/db37-doctor-default-cache-size-x.db'
for path in (DB, DBX):
    for suf in ('', '-wal', '-shm'):
        try:
            os.remove(path + suf)
        except FileNotFoundError:
            pass


def cli(db, *args, ok=True):
    env = dict(os.environ, TEAMCHAT_DB=db)
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode,
                                   r.stdout, r.stderr)
    return r


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-37', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-37',
        'wire default-cache-size guard')
    cli(db, 'post', 'lab', 'db-37', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: default_cache_size=-2000 '
        'default_cache_size_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but the
# file carries a foreign cache-size stamp
# in its header: every other facet stays
# exact and pre-db-37 doctor read this
# database healthy.
con = sqlite3.connect(DBX, isolation_level=None)
con.execute('CREATE TABLE tc_db37_seed(x)')
con.execute('DROP TABLE tc_db37_seed')
con.execute('PRAGMA default_cache_size=777')
size = con.execute(
    'PRAGMA default_cache_size').fetchone()[0]
assert size == 777, size
con.close()
seed(DBX)

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: default_cache_size=777 '
        'default_cache_size_problems=1') in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'page_size_problems=0' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: stamp survives,
# repeat agrees byte for byte.
con = sqlite3.connect(DBX)
size = con.execute(
    'PRAGMA default_cache_size').fetchone()[0]
assert size == 777, size
con.close()
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db37-doctor-default-cache-size-cli-ok')
