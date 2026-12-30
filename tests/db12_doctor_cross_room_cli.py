#!/usr/bin/env python3
"""db-12: doctor counts cross-room replies.

The write path sanitises reply_to to the same room
(src/security/reply_integrity), but the audit side only
counted dangling_replies -- a target that does not exist.
A legacy or hand-edited row whose reply_to names an
existing message in ANOTHER room therefore read doctor
healthy while rendering a foreign parent id across the
room-isolation boundary. tc_db_orphan_check now counts
cross_room_replies beside dangling_replies, folds it into
the orphans total doctor's healthy verdict already gates
on, and doctor names it on the orphans line. This guard
seeds its own database and pins:

- a healthy database with a legitimate same-room reply
  reports cross_room_replies=0, dangling_replies=0,
  orphans=0, healthy, exit 0;
- hand-editing one message's reply_to to a message in the
  other room flips doctor to unhealthy, exit nonzero,
  cross_room_replies=1 and orphans=1, while
  dangling_replies stays 0 (the parent exists) and
  integrity/fk/index/pragma/notnull/unique/fk/table/
  default all stay zero -- only the cross-room verdict
  flips;
- doctor repairs nothing: the cross-room link and the
  seeded rows survive afterwards and a repeat run agrees
  byte for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db12-doctor-cross-room.db'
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
cli('agent', 'db-12', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('room', 'other', 'isolated room')
cli('assign', 'lab', 'db-12', 'count cross-room replies in doctor')
cli('assign', 'other', 'db-12', 'foreign parent lives here')
cli('post', 'lab', 'db-12', 'lab opener')
cli('post', 'other', 'db-12', 'other opener')

con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    ids = dict(con.execute(
        'SELECT r.name, m.id FROM messages m '
        'JOIN rooms r ON r.id = m.room_id').fetchall())
finally:
    con.close()
assert set(ids) == {'lab', 'other'}, ids

# Legitimate same-room reply through the CLI write path.
cli('post', 'lab', 'db-12', '@%d' % ids['lab'], 'same-room reply')
out = cli('doctor').stdout
assert 'cross_room_replies=0' in out, out
assert 'dangling_replies=0' in out, out
assert 'orphans=0' in out, out
assert 'doctor: healthy' in out, out

# Hand-edit: the lab reply now points at the other room's
# opener. The parent exists, so nothing dangles; only the
# isolation boundary is crossed.
con = sqlite3.connect(DB)
con.execute("UPDATE messages SET reply_to = ? WHERE body = 'same-room reply'",
            (ids['other'],))
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'cross_room_replies=1' in r.stdout, r.stdout
assert 'dangling_replies=0' in r.stdout, r.stdout
assert 'orphans=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the cross-room verdict flips; data and facets are sound.
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'default_problems=0' in r.stdout, r.stdout

# Doctor repairs nothing: link + rows survive, repeat agrees.
con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    assert con.execute(
        "SELECT reply_to FROM messages WHERE body = 'same-room reply'"
    ).fetchone() == (ids['other'],)
    assert con.execute('SELECT COUNT(*) FROM messages').fetchone() == (3,)
finally:
    con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db12-doctor-cross-room-cli-ok')
