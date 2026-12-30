#!/usr/bin/env python3
"""db-40: doctor wiring of the
version-valid-for guard.

Header bytes 24..27 are the file
change counter and bytes 92..95 the
version-valid-for number SQLite
stamps equal to it on every header
write, and no guard doctor already
reports looks at either: the pragma
guard reads the four per-connection
settings db.c applies at open, the
auto-vacuum, encoding, application-
id, page-size, default-cache-size,
schema-format and reserved-header
guards read only their own header
fields, and every schema facet
reads tables, indexes or triggers.
A torn or foreign header stamp
passed them all, and doctor called
it healthy with nothing naming the
mismatch. Doctor now reports the
version-valid-for guard beside the
others and folds it into its exit
status:

- a CLI-created database reports
  change_counter equal to
  version_valid_for,
  version_valid_for_problems=0,
  healthy, exit 0;
- the same schema and rows in a file
  whose version-valid-for is one past
  the change counter (no pragma
  writes it, so the test writes the
  header bytes at offset 92 directly)
  flips doctor to unhealthy, exit
  nonzero, version_valid_for_
  problems=1, while the pragma,
  page-size, default-cache-size,
  schema-format and reserved-header
  facets stay clean;
- the stamp is live: the header
  numbers differ by one;
- doctor repairs nothing: the stamp
  survives, a repeat doctor run agrees
  byte for byte.
"""
import os
import re
import struct
import subprocess

DB = '/tmp/db40-doctor-version-valid-for.db'
DBX = '/tmp/db40-doctor-version-valid-for-x.db'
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


def header_numbers(db):
    with open(db, 'rb') as f:
        data = f.read(100)
    return (struct.unpack('>I', data[24:28])[0],
            struct.unpack('>I', data[92:96])[0])


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-40', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-40',
        'wire version-valid-for guard')
    cli(db, 'post', 'lab', 'db-40', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
m = re.search(r'doctor: change_counter=(\d+) '
              r'version_valid_for=(\d+) '
              r'version_valid_for_problems=0', out)
assert m, out
assert m.group(1) == m.group(2), out
assert int(m.group(1)) > 0, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but the
# header stamp is torn: every other facet
# stays exact and pre-db-40 doctor read
# this database healthy.
seed(DBX)
counter, valid_for = header_numbers(DBX)
assert counter > 0 and valid_for == counter, \
    (counter, valid_for)
with open(DBX, 'r+b') as f:
    f.seek(92)
    f.write(struct.pack('>I', counter + 1))
stamp = header_numbers(DBX)
assert stamp == (counter, counter + 1), stamp

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: change_counter=%d '
        'version_valid_for=%d '
        'version_valid_for_problems=1'
        % stamp) in r.stdout, r.stdout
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
assert header_numbers(DBX) == stamp, \
    header_numbers(DBX)
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)
assert header_numbers(DBX) == stamp, \
    header_numbers(DBX)

print('db40-doctor-version-valid-for-cli-ok')
