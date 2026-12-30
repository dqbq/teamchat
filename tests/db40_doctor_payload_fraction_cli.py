#!/usr/bin/env python3
"""db-40: doctor wiring of the
payload-fraction guard.

Header bytes 21, 22 and 23 are the
maximum/minimum embedded and leaf
payload fractions, fixed by the file
format at 64, 32 and 32 in every
database SQLite writes, and no guard
doctor already reports looks at them:
the pragma guard reads the four
per-connection settings db.c applies
at open, the auto-vacuum, encoding,
application-id, page-size, default-
cache-size, schema-format and
reserved-header guards read only
their own header fields, and every
schema facet reads tables, indexes
or triggers. A file another tool
rewrote passed them all, and doctor
called it healthy with nothing
naming the foreign fraction. Doctor
now reports the payload-fraction
guard beside the others and folds it
into its exit status:

- a CLI-created database reports
  payload_fractions=64/32/32,
  payload_fraction_problems=0,
  healthy, exit 0;
- the same schema and rows in a file
  carrying a foreign maximum fraction
  (no pragma writes it, so the test
  writes the header byte at offset 21
  directly) flips doctor to unhealthy,
  exit nonzero, payload_fractions=
  63/32/32, payload_fraction_
  problems=1, while the pragma,
  page-size, default-cache-size,
  schema-format and reserved-header
  facets stay clean;
- the stamp is live: the header byte
  at offset 21 is 63;
- doctor repairs nothing: the stamp
  survives, a repeat doctor run agrees
  byte for byte.
"""
import os
import subprocess

DB = '/tmp/db40-doctor-payload-fraction.db'
DBX = '/tmp/db40-doctor-payload-fraction-x.db'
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


def header_fractions(db):
    with open(db, 'rb') as f:
        f.seek(21)
        return f.read(3)


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-40', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-40',
        'wire payload-fraction guard')
    cli(db, 'post', 'lab', 'db-40', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: payload_fractions=64/32/32 '
        'payload_fraction_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but the
# header carries a foreign maximum
# fraction, as a file another tool
# rewrote would: every other facet stays
# exact and pre-db-40 doctor read this
# database healthy.
seed(DBX)
assert header_fractions(DBX) == bytes([64, 32, 32]), \
    header_fractions(DBX)
with open(DBX, 'r+b') as f:
    f.seek(21)
    f.write(bytes([63]))
stamp = header_fractions(DBX)
assert stamp == bytes([63, 32, 32]), stamp

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: payload_fractions=63/32/32 '
        'payload_fraction_problems=1') in r.stdout, \
    r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'page_size_problems=0' in r.stdout, r.stdout
assert ('default_cache_size_problems=0'
        in r.stdout), r.stdout
assert 'schema_format_problems=0' in r.stdout, \
    r.stdout
assert ('reserved_header_problems=0'
        in r.stdout), r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: stamp survives,
# repeat agrees byte for byte.
assert header_fractions(DBX) == stamp, \
    header_fractions(DBX)
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)
assert header_fractions(DBX) == stamp, \
    header_fractions(DBX)

print('db40-doctor-payload-fraction-cli-ok')
