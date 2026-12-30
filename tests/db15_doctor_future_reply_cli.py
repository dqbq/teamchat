#!/usr/bin/env python3
"""db-15: doctor counts future replies.

db-12/db-13/db-14 made doctor count cross-room, self and
negative replies, but a message whose reply_to names a
LATER same-room message still read healthy: the parent
exists (not dangling) in the same room (not cross-room),
is not the row itself and is not negative, yet no write
path can create it -- the reply target must pre-exist the
row, so a legitimate reply_to is always below the row id.
tc_db_orphan_check now counts future_replies beside
negative_replies, folds it into the orphans total doctor's
healthy verdict already gates on, and doctor names it on
the orphans line. This guard seeds its own database and
pins:

- a healthy database with a legitimate same-room reply to
  an earlier message, a later message, and a NULL reply_to
  opener reports future_replies=0, negative_replies=0,
  self_replies=0, cross_room_replies=0,
  dangling_replies=0, orphans=0, healthy, exit 0 (NULL/0
  openers and earlier replies never count);
- hand-editing the reply's reply_to to the later message
  flips doctor to unhealthy, exit nonzero,
  future_replies=1 and orphans=1, while dangling/
  cross-room/self/negative stay 0 and integrity/fk/index/
  pragma/notnull/unique/fk/table/default all stay zero --
  only the future-reply verdict flips;
- doctor repairs nothing: the future link and the seeded
  rows survive afterwards and a repeat run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db15-doctor-future-reply.db'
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
cli('agent', 'db-15', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-15', 'count future replies in doctor')
cli('post', 'lab', 'db-15', 'lab opener')

con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    opener = con.execute(
        "SELECT id FROM messages WHERE body = 'lab opener'"
    ).fetchone()[0]
finally:
    con.close()

# Legitimate same-room reply to the earlier opener, then a
# later message, then a NULL reply_to on the opener: none
# is a future reply, doctor stays healthy.
cli('post', 'lab', 'db-15', '@%d' % opener, 'same-room reply')
cli('post', 'lab', 'db-15', 'later message')
con = sqlite3.connect(DB)
con.execute("UPDATE messages SET reply_to = NULL WHERE id = ?",
            (opener,))
con.commit()
reply, later = con.execute(
    "SELECT id FROM messages WHERE body IN"
    " ('same-room reply', 'later message') ORDER BY id"
).fetchall()
reply, later = reply[0], later[0]
assert reply < later, (reply, later)
con.close()
out = cli('doctor').stdout
assert 'future_replies=0' in out, out
assert 'negative_replies=0' in out, out
assert 'self_replies=0' in out, out
assert 'cross_room_replies=0' in out, out
assert 'dangling_replies=0' in out, out
assert 'orphans=0' in out, out
assert 'doctor: healthy' in out, out

# Hand-edit: the reply now points at the later message.
# The parent exists in the same room, so nothing dangles,
# crosses, self-links or goes negative; only the future
# link is corrupt.
con = sqlite3.connect(DB)
con.execute("UPDATE messages SET reply_to = ? WHERE id = ?",
            (later, reply))
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'future_replies=1' in r.stdout, r.stdout
assert 'negative_replies=0' in r.stdout, r.stdout
assert 'self_replies=0' in r.stdout, r.stdout
assert 'cross_room_replies=0' in r.stdout, r.stdout
assert 'dangling_replies=0' in r.stdout, r.stdout
assert 'orphans=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the future-reply verdict flips; data/facets sound.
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
        'SELECT reply_to FROM messages WHERE id = ?', (reply,)
    ).fetchone() == (later,)
    assert con.execute('SELECT COUNT(*) FROM messages').fetchone() == (3,)
finally:
    con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db15-doctor-future-reply-cli-ok')
