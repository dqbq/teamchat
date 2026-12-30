#!/usr/bin/env python3
"""db-38: doctor wiring of the
schema-format guard.

db.c never sets PRAGMA legacy_file_format,
so a database it creates carries schema
format 4 in its header -- and no guard
doctor already reports looks at it: the
pragma guard reads the four per-connection
settings db.c applies at open, the
auto-vacuum, encoding, application-id,
page-size and default-cache-size guards
read only their own header fields, and
every schema facet reads tables, indexes
or triggers. A file another tool created
in legacy format passed them all, and
doctor called it healthy with nothing
naming the foreign format. Doctor now
reports the schema-format guard beside
the others and folds it into its exit
status:

- a CLI-created database reports
  schema_format=4, schema_format_problems=0,
  healthy, exit 0;
- the same schema and rows in a file
  carrying legacy format 1 in its header
  (the header a legacy-created file
  carries; PRAGMA legacy_file_format is
  a no-op in current SQLite, so the test
  writes the header field directly)
  flips doctor to unhealthy, exit
  nonzero, schema_format=1,
  schema_format_problems=1, while the
  pragma, page-size and default-cache-size
  facets stay clean;
- the format is live: the header field at
  offset 44 is not 4;
- doctor repairs nothing: the format
  survives, a repeat doctor run agrees
  byte for byte.
"""
import os
import subprocess

DB = '/tmp/db38-doctor-schema-format.db'
DBX = '/tmp/db38-doctor-schema-format-x.db'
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


def header_format(db):
    with open(db, 'rb') as f:
        f.seek(44)
        return int.from_bytes(f.read(4), 'big')


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-38', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-38',
        'wire schema-format guard')
    cli(db, 'post', 'lab', 'db-38', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: schema_format=4 '
        'schema_format_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but the
# header carries legacy schema format 1,
# as a file created by a legacy-format
# tool would: every other facet stays
# exact and pre-db-38 doctor read this
# database healthy.
seed(DBX)
assert header_format(DBX) == 4, header_format(DBX)
with open(DBX, 'r+b') as f:
    f.seek(44)
    f.write((1).to_bytes(4, 'big'))
fmt = header_format(DBX)
assert fmt == 1, fmt

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: schema_format=1 '
        'schema_format_problems=1') in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'page_size_problems=0' in r.stdout, r.stdout
assert ('default_cache_size_problems=0'
        in r.stdout), r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: format survives,
# repeat agrees byte for byte.
assert header_format(DBX) == fmt, header_format(DBX)
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)
assert header_format(DBX) == fmt, header_format(DBX)

print('db38-doctor-schema-format-cli-ok')
