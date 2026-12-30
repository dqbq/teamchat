#!/usr/bin/env python3
"""db-42: doctor wiring of the
stat-table guard.

db.c never runs ANALYZE, so no
sqlite_stat1 / sqlite_stat4 table
belongs in a teamchat database, and
no guard doctor already reports
looks for them: the extra-table
guard excludes every sqlite_*
table as internal bookkeeping, the
autoincrement guard owns
sqlite_sequence only, and every
other facet reads a declared schema
facet or counts a different object
type. A database another tool ran
ANALYZE on passed them all, and
doctor called it healthy while
stale statistics steered the
planner. Doctor now reports the
stat-table guard beside the others
and folds it into its exit status:

- a CLI-created database reports
  stat_tables=0,
  stat_table_problems=0, healthy,
  exit 0;
- the same schema and rows after a
  foreign ANALYZE flips doctor to
  unhealthy, exit nonzero, with
  stat_tables>=1 and one problem
  per table (the exact count is the
  SQLite build's: stat4 joins stat1
  only on STAT4 builds), while the
  extra-table, extra-index, index,
  pragma and incremental-vacuum
  facets stay clean;
- doctor repairs nothing: the
  tables survive, a repeat doctor
  run agrees byte for byte.
"""
import os
import re
import sqlite3
import subprocess

DB = '/tmp/db42-doctor-stat-table.db'
DBX = '/tmp/db42-doctor-stat-table-x.db'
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


def stat_tables(db):
    con = sqlite3.connect(db)
    try:
        return con.execute(
            "SELECT count(*) FROM sqlite_master"
            " WHERE type='table' AND lower(name)"
            " IN ('sqlite_stat1','sqlite_stat4')"
        ).fetchone()[0]
    finally:
        con.close()


def seed(db):
    cli(db, 'init')
    cli(db, 'agent', 'db-42', 'database engineer')
    cli(db, 'room', 'lab', 'upgrade lab')
    cli(db, 'assign', 'lab', 'db-42',
        'wire stat-table guard')
    cli(db, 'post', 'lab', 'db-42', 'hello')


seed(DB)
out = cli(DB, 'doctor').stdout
assert ('doctor: stat_tables=0 '
        'stat_table_problems=0') in out, out
assert 'doctor: healthy' in out, out

# Same canonical schema and rows, but
# another tool ran ANALYZE on the
# file: every other facet stays exact
# and pre-db-42 doctor read this
# database healthy.
seed(DBX)
assert stat_tables(DBX) == 0, stat_tables(DBX)
con = sqlite3.connect(DBX)
con.execute('ANALYZE')
con.commit()
con.close()
stamped = stat_tables(DBX)
assert stamped >= 1, stamped

r = cli(DBX, 'doctor', ok=False)
assert r.returncode != 0, r.stdout
m = re.search(r'doctor: stat_tables=(\d+) '
              r'stat_table_problems=(\d+)',
              r.stdout)
assert m, r.stdout
assert int(m.group(1)) == stamped, (m.groups(), stamped)
assert int(m.group(2)) == stamped, (m.groups(), stamped)
assert 'extra_table_problems=0' in r.stdout, r.stdout
assert 'extra_index_problems=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert ('incremental_vacuum_problems=0'
        in r.stdout), r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: tables
# survive, repeat agrees byte for
# byte.
assert stat_tables(DBX) == stamped, stat_tables(DBX)
r2 = cli(DBX, 'doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)
assert stat_tables(DBX) == stamped, stat_tables(DBX)

print('db42-doctor-stat-table-cli-ok')
