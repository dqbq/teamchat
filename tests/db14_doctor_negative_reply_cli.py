#!/usr/bin/env python3
"""db-14: doctor counts negative reply_to links.

db-12/db-13 made doctor count cross-room and self replies,
but a message whose reply_to is NEGATIVE still read healthy:
dangling requires reply_to > 0, and cross-room/self likewise
never see it, yet no write path can create it -- the facade
refuses reply_to < 0 and reply_integrity neutralises it.
tc_db_orphan_check now counts negative_replies beside
self_replies, folds it into the orphans total doctor's
healthy verdict already gates on, and doctor names it on
the orphans line. This guard seeds its own database and
pins:

- a healthy database with a legitimate same-room reply and
  a NULL reply_to opener reports negative_replies=0,
  self_replies=0, cross_room_replies=0, dangling_replies=0,
  orphans=0, healthy, exit 0 (NULL/0 openers never count);
- hand-editing the reply's reply_to to -7 flips doctor to
  unhealthy, exit nonzero, negative_replies=1 and orphans=1,
  while dangling/cross-room/self stay 0 and integrity/fk/
  index/pragma/notnull/unique/fk/table/default all stay
  zero -- only the negative-reply verdict flips;
- doctor repairs nothing: the negative link and the seeded
  rows survive afterwards and a repeat run agrees byte
  for byte.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db14-doctor-negative-reply.db'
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
cli('agent', 'db-14', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-14', 'count negative replies in doctor')
cli('post', 'lab', 'db-14', 'lab opener')

con = sqlite3.connect('file:%s?mode=ro' % DB, uri=True)
try:
    opener = con.execute(
        "SELECT id FROM messages WHERE body = 'lab opener'"
    ).fetchone()[0]
finally:
    con.close()

# Legitimate same-room reply through the CLI write path,
# then a NULL reply_to on the opener: neither is a
# negative reply, doctor stays healthy.
cli('post', 'lab', 'db-14', '@%d' % opener, 'same-room reply')
con = sqlite3.connect(DB)
con.execute("UPDATE messages SET reply_to = NULL WHERE id = ?",
            (opener,))
con.commit()
con.close()
out = cli('doctor').stdout
assert 'negative_replies=0' in out, out
assert 'self_replies=0' in out, out
assert 'cross_room_replies=0' in out, out
assert 'dangling_replies=0' in out, out
assert 'orphans=0' in out, out
assert 'doctor: healthy' in out, out

# Hand-edit: the reply now points at -7. Dangling needs
# reply_to > 0, so nothing dangles, crosses or self-links;
# only the negative link is corrupt.
con = sqlite3.connect(DB)
reply = con.execute(
    "SELECT id FROM messages WHERE body = 'same-room reply'"
).fetchone()[0]
con.execute("UPDATE messages SET reply_to = -7 WHERE id = ?",
            (reply,))
con.commit()
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, (r.returncode, r.stdout)
assert 'negative_replies=1' in r.stdout, r.stdout
assert 'self_replies=0' in r.stdout, r.stdout
assert 'cross_room_replies=0' in r.stdout, r.stdout
assert 'dangling_replies=0' in r.stdout, r.stdout
assert 'orphans=1' in r.stdout, r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout
# Only the negative-reply verdict flips; data/facets sound.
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
    ).fetchone() == (-7,)
    assert con.execute('SELECT COUNT(*) FROM messages').fetchone() == (2,)
finally:
    con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0 and r2.stdout == r.stdout, (r2.stdout, r.stdout)

print('db14-doctor-negative-reply-cli-ok')
