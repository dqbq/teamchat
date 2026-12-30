"""db-72: doctor wiring of the
deprecated-format-text guard.

Earlier text facets pass a
deprecated format: U+206A-
U+206F in an agent name, a room
topic, a task and a message
body are stored as text
(db-48), non-empty (db-49),
valid UTF-8 (db-50), NUL-free
(db-51), C0/DEL-free (db-52),
C1-free (db-61), bidi-free
(db-62), Tags-free (db-63),
noncharacter-free (db-64),
private-use-free (db-65),
zero-width-free (db-66),
separator-free (db-67),
replacement-free (db-69) and
invisible-operator-free (db-71
left U+206A clean) -- yet
they render as nothing, so
lookalike names stay distinct
and bodies hide markers past
readers. Doctor now reports the
deprecated-format-text guard
beside the others, folded into
exit:

- a CLI-created database reports
  deprecated_format_text all
  clean, problems=0, healthy,
  exit 0; a NULL reply_to opener
  (db-13 legacy) keeps it
  healthy, and neighbour code
  points U+2065, U+2070, U+00A0
  and an emoji stay healthy;
- foreign deprecated-format rows
  flip doctor to unhealthy, exit
  nonzero, all four wrong,
  deprecated_format_text_
  problems=4, while integrity,
  FK, orphans, table, notnull,
  unique, text_storage,
  empty_payload, utf8_text,
  nul_text, control_text,
  c1_text, bidi_text, tag_text,
  noncharacter_text,
  private_use_text,
  zero_width_text, separator_text,
  replacement_text and
  invisible_operator_text facets
  stay clean;
- doctor repairs nothing; repeat
  doctor agrees byte for byte.
Held db-68/db-70 not duplicated.
"""
import os
import sqlite3
import subprocess

DB = '/tmp/db72-doctor-deprecated-format-text.db'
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
cli('agent', 'db-72', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-72',
    'wire deprecated format guard')
cli('post', 'lab', 'db-72', 'hello deprecated format')

out = cli('doctor').stdout
assert ('doctor: deprecated_format_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'deprecated_format_text_problems=0') in out, out
assert 'doctor: healthy' in out, out

# NULL reply_to legacy opener
# (db-13): doctor stays healthy.
con = sqlite3.connect(DB)
con.execute(
    'UPDATE messages SET reply_to=NULL'
    ' WHERE id=1')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'deprecated_format_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Neighbours stay clean: U+2065
# unassigned, U+2070 superscript
# zero, U+00A0 and an emoji
# are ordinary text to every
# facet, doctor included.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('neighbour','x'||char(8293)"
    '||char(8304)'
    '||char(160)||char(128512))')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'deprecated_format_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign rows: other facets stay
# clean; pre-db-72 read healthy.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(8298),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('dep-topic',char(8301)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(8300))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(8302)"
    '||char(8303))')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 3, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: deprecated_format_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'deprecated_format_text_problems=4') in r.stdout, \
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
assert 'invisible_operator_text_problems=0' in r.stdout, \
    r.stdout
assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing:
# deprecated-format rows survive,
# repeat agrees byte for byte.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(8302)"
    '||char(8303)'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db72-doctor-deprecated-format-text-cli-ok')
