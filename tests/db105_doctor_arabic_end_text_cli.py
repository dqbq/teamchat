"""db-105: doctor wiring of the
arabic-end-text guard.

Earlier facets pass U+061D,
the arabic end mark, in
an agent name, room topic, task
and message body is stored as text
(db-48), non-empty (db-49), valid
UTF-8 (db-50), NUL-free (db-51),
C0/DEL-free (db-52), C1-free
(db-61), bidi-free (db-62),
Tags-free (db-63), noncharacter-
free (db-64), private-use-free
(db-65), zero-width-free (db-66),
separator-free (db-67),
replacement-free (db-69),
invisible-operator-free (db-71),
deprecated-format-free (db-72),
object-replacement-free (db-73),
soft-hyphen-free (db-74),
grapheme-joiner-free (db-75),
specials-unassigned-free (db-79),
unassigned-format-free (db-80), shorthand-format-free (db-81),
musical-format-free (db-82), egyptian-format-free (db-84),
mongolian-format-free (db-87), arabic-format-free (db-89), arabic-currency-free (db-90), arabic-end-of-ayah-free (db-91), syriac-abbreviation-free (db-95), brahmi-number-joiner-free (db-99), braille-blank-free (db-103) -- yet it shows as nothing or a stray end marker, lookalike names stay
distinct rows and bodies hide markers.
Doctor reports it beside the others, folded into exit:

- a CLI-created database reports
  arabic_end_text all clean,
  problems=0, healthy, exit 0; a NULL
  reply_to opener (db-13 legacy) and neighbours
  U+061C, U+061E, U+061F, U+20AC, U+00A0,
  emoji stay healthy;
- foreign U+061D rows
  flip doctor to unhealthy, exit
  nonzero, all four wrong,
  arabic_end_text_problems=4,
  while integrity, FK, orphans,
  table, notnull, unique,
  text_storage, empty_payload,
  utf8_text, nul_text, control_text,
  c1_text, bidi_text, tag_text,
  noncharacter_text, private_use_text,
  zero_width_text, separator_text,
  replacement_text, invisible_operator_text,
  deprecated_format_text, object_
  replacement_text, soft_hyphen_text,
  grapheme_joiner_text, specials_unassigned_text,
  unassigned_format_text, shorthand_format_text, musical_format_text
  egyptian_format_text, mongolian_format_text, arabic_format_text, arabic_currency_mark_text, arabic_end_of_ayah_text, syriac_abbreviation_text, brahmi_number_joiner_text and braille_blank_text stay clean;
- doctor repairs nothing; repeat agrees.
Held db-68/db-70/db-77/db-78/db-83/db-86 kept."""
import os
import sqlite3
import subprocess

DB = '/tmp/db105-doctor-arabic-end-text.db'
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
cli('agent', 'db-105', 'database engineer')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'db-105',
    'wire arabic end guard')
cli('post', 'lab', 'db-105', 'hello arabic end')

out = cli('doctor').stdout
assert ('doctor: arabic_end_text agents=clean '
        'rooms=clean tasks=clean '
        'messages=clean '
        'arabic_end_text_problems=0') in out, out
assert 'doctor: healthy' in out, out

# NULL reply_to legacy opener (db-13).
con = sqlite3.connect(DB)
con.execute(
    'UPDATE messages SET reply_to=NULL'
    ' WHERE id=1')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'arabic_end_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Neighbours U+061C/U+061E/U+061F/U+20AC/U+00A0/emoji clean.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('neighbour','x'||char(1564)"
    '||char(1566)||char(1567)||char(8364)||char(160)||char(128512))')
con.commit()
con.close()
out = cli('doctor').stdout
assert 'arabic_end_text_problems=0' in out, out
assert 'doctor: healthy' in out, out

# Foreign rows: other facets clean.
con = sqlite3.connect(DB)
con.execute(
    'INSERT INTO agents(name,role)'
    " VALUES('alice'||char(1565),'foreign')")
con.execute(
    'INSERT INTO rooms(name,topic)'
    " VALUES('sh-topic',char(1565)||'topic')")
con.execute(
    'INSERT INTO tasks(room_id,agent_id,task)'
    " VALUES(1,1,'wire'||char(1565))")
con.execute(
    'INSERT INTO messages(room_id,agent_id,'
    "body) VALUES(1,1,'x'||char(1565)"
    '||char(1565))')
con.commit()
n = con.execute(
    'SELECT COUNT(*) FROM agents'
    " WHERE typeof(name)='text'").fetchone()[0]
assert n == 3, n
con.close()

r = cli('doctor', ok=False)
assert r.returncode != 0, r.stdout
assert ('doctor: arabic_end_text agents=wrong '
        'rooms=wrong tasks=wrong '
        'messages=wrong '
        'arabic_end_text_problems=4') in r.stdout, \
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
assert 'deprecated_format_text_problems=0' in r.stdout, \
    r.stdout
assert 'object_replacement_text_problems=0' in r.stdout, \
    r.stdout
assert 'soft_hyphen_text_problems=0' in r.stdout, \
    r.stdout
assert 'grapheme_joiner_text_problems=0' in r.stdout, \
    r.stdout
assert 'specials_unassigned_text_problems=0' in r.stdout, \
    r.stdout
assert 'unassigned_format_text_problems=0' in r.stdout, r.stdout
assert 'shorthand_format_text_problems=0' in r.stdout, r.stdout
assert 'musical_format_text_problems=0' in r.stdout, r.stdout; assert 'egyptian_format_text_problems=0' in r.stdout, r.stdout
assert 'mongolian_format_text_problems=0' in r.stdout, r.stdout
assert 'arabic_format_text_problems=0' in r.stdout, r.stdout; assert 'arabic_currency_mark_text_problems=0' in r.stdout, r.stdout; assert 'arabic_end_of_ayah_text_problems=0' in r.stdout, r.stdout; assert 'syriac_abbreviation_text_problems=0' in r.stdout, r.stdout; assert 'brahmi_number_joiner_text_problems=0' in r.stdout, r.stdout; assert 'braille_blank_text_problems=0' in r.stdout, r.stdout; assert 'doctor: unhealthy' in r.stdout, r.stdout

# Doctor repairs nothing; repeat agrees.
con = sqlite3.connect(DB)
n = con.execute(
    'SELECT COUNT(*) FROM messages'
    " WHERE body='x'||char(1565)"
    '||char(1565)'
).fetchone()[0]
assert n == 1, n
con.close()
r2 = cli('doctor', ok=False)
assert r2.returncode != 0, r2.stdout
assert r2.stdout == r.stdout, (r.stdout, r2.stdout)

print('db105-doctor-arabic-end-text-cli-ok')
