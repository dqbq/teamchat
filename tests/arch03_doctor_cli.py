#!/usr/bin/env python3
"""arch-03: CLI doctor wiring of the read-only facade audits.

tc_db_integrity_check (db-02) and tc_db_orphan_check (arch-05)
were facade-only: proven by header_test.c but unreachable from the
shipped CLI, so checking a live database still needed raw SQL.
`teamchat doctor` wires both through tc_open (api-02 agent-counts
pattern). This guard seeds its own database through the CLI and
pins:

- a healthy database prints zero integrity/fk/orphan counts, a
  live schema_version, user_version 1 (stamped by the db-02
  migration guard on open), the
  word healthy, and exits 0; a second run agrees exactly (the
  audit is read-only, it cannot move the cookie it reports);
- hand-inserted orphan rows (a message in a missing room replying
  to a missing message, as a legacy/hand-edited file could hold)
  flip the verdict: orphans=2 with messages_missing_room=1 and
  dangling_replies=1, fk_violations>=1, unhealthy, exit nonzero;
- doctor repairs nothing: the orphan row is still there after
  the unhealthy run, and counts are unchanged on a repeat run.
"""
import os
import re
import sqlite3
import subprocess

DB = '/tmp/arch03-doctor.db'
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


cli('init')
cli('agent', 'arch-03', 'architecture specialist')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'arch-03', 'wire doctor')
cli('post', 'lab', 'arch-03', 'hello')

out = cli('doctor').stdout
m = re.search(r'doctor: integrity_errors=(\d+) fk_violations=(\d+) '
              r'schema_version=(\d+) user_version=(\d+) orphans=(\d+)',
              out)
assert m, out
integ, fk, schema, user, orphans = (int(x) for x in m.groups())
assert integ == 0 and fk == 0 and orphans == 0, out
assert schema > 0, out
assert user == 1, out
assert 'doctor: healthy' in out, out
assert 'messages_missing_room=0' in out, out
assert 'dangling_replies=0' in out, out

# Read-only: a second run is byte-identical.
assert cli('doctor').stdout == out

# Legacy/hand-edited damage the facade itself would never write:
# a message whose room and reply parent do not exist. Python's
# sqlite3 leaves foreign_keys off by default, like an old writer.
con = sqlite3.connect(DB)
agent_id = con.execute(
    "SELECT id FROM agents WHERE name='arch-03'").fetchone()[0]
con.execute(
    "INSERT INTO messages(room_id,agent_id,body,reply_to) "
    "VALUES(999999,?,'orphan',888888)", (agent_id,))
con.commit()
rows_before = con.execute("SELECT COUNT(*) FROM messages").fetchone()[0]
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r
assert 'doctor: unhealthy' in r.stdout, r.stdout
assert 'orphans=2' in r.stdout, r.stdout
assert 'messages_missing_room=1' in r.stdout, r.stdout
assert 'dangling_replies=1' in r.stdout, r.stdout
assert 'messages_missing_agent=0' in r.stdout, r.stdout
m = re.search(r'fk_violations=(\d+)', r.stdout)
assert m and int(m.group(1)) >= 1, r.stdout
assert 'integrity_errors=0' in r.stdout, r.stdout

# Repairs nothing and is repeatable: same verdict, row still there.
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2, r)
con = sqlite3.connect(DB)
rows_after = con.execute("SELECT COUNT(*) FROM messages").fetchone()[0]
con.close()
assert rows_after == rows_before, (rows_before, rows_after)

print('arch03-doctor-cli-ok')
