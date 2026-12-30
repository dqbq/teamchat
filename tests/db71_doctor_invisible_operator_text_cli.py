"""db-71: doctor wiring of the
invisible-operator-text guard.

Earlier text facets pass an
invisible operator: U+2061-
U+2064 in an agent name, a room
topic, a task and a message
body are stored as text
(db-48), non-empty (db-49),
valid UTF-8 (db-50), NUL-free
(db-51), C0/DEL-free (db-52),
C1-free (db-61), bidi-free
(db-62), Tags-free (db-63),
noncharacter-free (db-64),
private-use-free (db-65),
zero-width-free (db-66, which
left U+2061 clean as neighbour),
separator-free (db-67) and
replacement-free (db-69) -- yet
they render as nothing, so
lookalike names stay distinct
and bodies hide markers past
readers. Doctor now reports the
invisible-operator-text guard
beside the others, folded into
exit:

- a CLI-created database reports
  invisible_operator_text all
  clean, problems=0, healthy,
  exit 0; a NULL reply_to opener
  (db-13 legacy) keeps it
  healthy, and neighbour code
  points U+2065, U+206A, U+00A0
  and an emoji stay healthy;
- foreign invisible-operator rows
  flip doctor to unhealthy, exit
  nonzero, all four wrong,
  invisible_operator_text_
  problems=4, while integrity,
  FK, orphans, table, notnull,
  unique, text_storage,
  empty_payload, utf8_text,
  nul_text, control_text,
  c1_text, bidi_text, tag_text,
  noncharacter_text,
  private_use_text,
  zero_width_text, separator_text
  and invisible_operator_text facets
  stay clean;
- doctor repairs nothing: the
  rows survive, a repeat doctor
  run agrees byte for byte.
Held db-68/db-70 not duplicated.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db71-doctor-invisible-operator-text.db'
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
        assert r.returncode == 0, (args, r.returncode,
                                   r.stdout, r.stderr)
    return r


cli('init')
cli('agent', 'db-71', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-71',
    'wire invisible operator guard')
cli('post', 'lab', 'db-71', 'hello invisible operator')

out = cli('doctor').stdout
assert ('doctor: invisible_operator_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'invisible_operator_text_problems=0') in out, out
assert 'doctor: healthy' in out, out

# NULL reply_to is the legacy
# opener spelling (db-13):
# doctor stays healthy.
con = sqlite3.connect(DB)
con.execute(
    'UPDATE messages SET reply_to=NULL'
    ' WHERE id=1')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'invisible_operator_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Neighbours stay clean: U+2065
# unassigned, U+206A deprecated
# format, U+00A0 and an emoji
# are ordinary text to every
# facet, doctor included.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('neighbour','x'||char(8293)"
    '||char(8298)'
    '||char(160)||char(128512))')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'invisible_operator_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign invisible-operator
# rows: every other facet stays
# clean; pre-db-71 doctor read
# healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(8289),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('inv-topic',char(8292)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(8290))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(8291)"
    '||char(8292))')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 3, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: invisible_operator_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'invisible_operator_text_problems=4') in r.stdout, \
    r.stdout
assert 'integrity_errors=0' in r.stdout, r.stdout
assert 'fk_violations=0' in r.stdout, r.stdout
assert 'orphans=0' in r.stdout, r.stdout
assert 'table_problems=0' in r.stdout, r.stdout
assert 'notnull_problems=0' in r.stdout, r.stdout
assert 'unique_problems=0' in r.stdout, r.stdout
assert 'text_storage_problems=0' in r.stdout, \
    r.stdout
assert 'empty_payload_problems=0' in r.stdout, \
    r.stdout
assert 'utf8_text_problems=0' in r.stdout, r.stdout
assert 'nul_text_problems=0' in r.stdout, r.stdout
assert 'control_text_problems=0' in r.stdout, \
    r.stdout
assert 'c1_text_problems=0' in r.stdout, r.stdout
assert 'bidi_text_problems=0' in r.stdout, r.stdout
assert 'tag_text_problems=0' in r.stdout, r.stdout
assert 'noncharacter_text_problems=0' in r.stdout, \
    r.stdout
assert 'private_use_text_problems=0' in r.stdout, \
    r.stdout
assert 'zero_width_text_problems=0' in r.stdout, \
    r.stdout
assert 'separator_text_problems=0' in r.stdout, \
    r.stdout
assert 'replacement_text_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# invisible-operator rows survive,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(8291)"
    '||char(8292)'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db71-doctor-invisible-operator-text-cli-ok')
