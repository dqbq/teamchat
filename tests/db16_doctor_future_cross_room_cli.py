#!/usr/bin/env python3
"""db-16: future replies are disjoint from cross-room replies.

db-15 counted future_replies (reply_to naming a later
existing message) and its header promised "in the same
room", but the SQL only JOINed the parent and checked
reply_to > id. A reply pointing at a later message in
ANOTHER room therefore counted in both cross_room_replies
and future_replies, inflating the orphans total to 2 for
one corrupt link -- the same disjoint-category lesson as
db-15's dangling fix. The future query now also requires
p.room_id IS m.room_id, so a later cross-room parent is
cross-room only and a later same-room parent is future
only. This guard seeds its own database and pins:

- a healthy database with a legitimate same-room reply to
  an earlier message, a later other-room message and a
  later same-room message reports cross_room_replies=0,
  future_replies=0, dangling/self/negative=0, orphans=0,
  healthy, exit 0;
- hand-editing the reply's reply_to to the later
  other-room message flips doctor to unhealthy, exit
  nonzero, cross_room_replies=1, future_replies=0 and
  orphans=1 (not 2), while dangling/self/negative stay 0
  and integrity/fk/index/pragma/notnull/unique/fk/table/
  default all stay zero;
- hand-editing it instead to the later same-room message
  reports future_replies=1, cross_room_replies=0,
  orphans=1, unhealthy -- the future count itself is
  unchanged for its own category;
- doctor repairs nothing: the link and seeded rows
  survive afterwards and a repeat run agrees byte for
  byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db16-doctor-future-cross-room.db'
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
cli('agent', 'db-16', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('room', 'other', 'isolated room')
cli('assign', 'lab', 'db-16', 'future disjoint from cross-room')
cli('assign', 'other', 'db-16', 'foreign parent lives here')
cli('post', 'lab', 'db-16', 'lab opener')

con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    opener = con.execute(
        "SELECT id FROM messages WHERE body = 'lab opener'"
    ).fetchone()[0]
finally:
    con.close()

# Legitimate same-room reply to the earlier opener, then a
# later message in each room: none is corrupt yet.
cli('post', 'lab', 'db-16', '@%d' % opener, 'same-room reply')
cli('post', 'other', 'db-16', 'other later message')
cli('post', 'lab', 'db-16', 'lab later message')
con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    ids = dict(con.execute(
        'SELECT body, id FROM messages').fetchall())
finally:
    con.close()
reply = ids['same-room reply']
other_later = ids['other later message']
lab_later = ids['lab later message']
assert reply < other_later < lab_later, ids
out = cli('doctor').stdout
assert 'cross_room_replies=0' in out, out
assert 'future_replies=0' in out, out
assert 'dangling_replies=0' in out, out
assert 'self_replies=0' in out, out
assert 'negative_replies=0' in out, out
assert 'orphans=0' in out, out
assert 'doctor: healthy' in out, out

# Hand-edit: the reply now points at the later other-room
# message. One corrupt link, one category: cross-room
# only, never also future, orphans=1 not 2.
con = sqlite3.connect(DB)
con.execute("UPDATE messages SET reply_to = ? WHERE id = ?",
            (other_later, reply))
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'cross_room_replies=1' in r.stdout, r.stdout
assert 'future_replies=0' in r.stdout, r.stdout
assert 'dangling_replies=0' in r.stdout, r.stdout
assert 'self_replies=0' in r.stdout, r.stdout
assert 'negative_replies=0' in r.stdout, r.stdout
assert 'orphans=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the cross-room verdict flips; data/facets sound.
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'index_problems=0' in r.stdout, r.stdout
assert 'pragma_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'fk_problems=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'default_problems=0' in r.stdout, r.stdout

# Hand-edit instead to the later same-room message: now
# future only, cross-room back to 0, still orphans=1.
con = sqlite3.connect(DB)
con.execute("UPDATE messages SET reply_to = ? WHERE id = ?",
            (lab_later, reply))
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'future_replies=1' in r.stdout, r.stdout
assert 'cross_room_replies=0' in r.stdout, r.stdout
assert 'dangling_replies=0' in r.stdout, r.stdout
assert 'self_replies=0' in r.stdout, r.stdout
assert 'negative_replies=0' in r.stdout, r.stdout
assert 'orphans=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing: link + rows survive, repeat agrees.
con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    assert con.execute(
        'SELECT reply_to FROM messages WHERE id = ?', (reply,)
    ).fetchone() == (lab_later,)
    assert con.execute('SELECT COUNT(*) FROM messages').fetchone() == (4,)
finally:
    con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db16-doctor-future-cross-room-cli-ok')
