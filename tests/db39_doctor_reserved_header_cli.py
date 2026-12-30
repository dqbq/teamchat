#!/usr/bin/env python3
"""db-39: doctor wiring of the
reserved-header guard.

Header bytes 72..91 are reserved for
expansion and must be zero in every
database SQLite writes, and no guard
doctor already reports looks at them:
the pragma guard reads the four
per-connection settings db.c applies
at open, the auto-vacuum, encoding,
application-id, page-size, default-
cache-size and schema-format guards
read only their own header fields, and
every schema facet reads tables,
indexes or triggers. A file another
tool marked in the reserved space
passed them all, and doctor called it
healthy with nothing naming the
foreign stamp. Doctor now reports the
reserved-header guard beside the
others and folds it into its exit
status:

- a CLI-created database reports
  reserved_header_zero_bytes=20,
  reserved_header_problems=0, healthy,
  exit 0;
- the same schema and rows in a file
  carrying a foreign stamp in the
  reserved bytes (no pragma writes
  them, so the test writes the header
  byte at offset 72 directly) flips
  doctor to unhealthy, exit nonzero,
  reserved_header_zero_bytes=19,
  reserved_header_problems=1, while
  the pragma, page-size, default-cache-
  size and schema-format facets stay
  clean;
- the stamp is live: the header byte
  at offset 72 is not zero;
- doctor repairs nothing: the stamp
  survives, a repeat doctor run agrees
  byte for byte.
"""
import os
import subprocess

DB = '/tmp/db39-doctor-reserved-header.db'
DBX = '/tmp/db39-doctor-reserved-header-x.db'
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


def header_reserved(db):
    with open(db, 'rb') as f:
        f.seek(72)
        return f.read(20)


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-39', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-39',
        'wire reserved-header guard')
    cli(db, 'post', 'lab', 'db-39', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: reserved_header_zero_bytes=20 '
        'reserved_header_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but the
# header carries a foreign stamp in the
# reserved bytes, as a file another tool
# marked would: every other facet stays
# exact and pre-db-39 doctor read this
# database healthy.
seed(DBX)
assert header_reserved(DBX) == bytes(20), \
    header_reserved(DBX)
with open(DBX, 'r+b') as f:
    f.seek(72)
    f.write(bytes([0xa5]))
stamp = header_reserved(DBX)
assert stamp[0] == 0xa5, stamp
assert stamp[1:] == bytes(19), stamp

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: reserved_header_zero_bytes=19 '
        'reserved_header_problems=1') in r.stdout, \
    r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'page_size_problems=0' in r.stdout, r.stdout
assert ('default_cache_size_problems=0'
        in r.stdout), r.stdout
assert 'schema_format_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: stamp survives,
# repeat agrees byte for byte.
assert header_reserved(DBX) == stamp, \
    header_reserved(DBX)
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)
assert header_reserved(DBX) == stamp, \
    header_reserved(DBX)

print('db39-doctor-reserved-header-cli-ok')
