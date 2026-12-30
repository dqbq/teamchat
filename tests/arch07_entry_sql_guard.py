#!/usr/bin/env python3
"""arch-07: entry-point SQL ratchet guard.

module_boundaries.py guards the src/ layers and arch-05 guards the
entry-point symbols, but neither stops new raw SQL creeping into
the two root entry files (teamchat.c, teamserver.c). Every prep()
added there undoes the organised library/module extraction one
statement at a time, and CI stays green while it happens: the
facade equivalent (tc_messages_since, tc_rooms_list, ...) simply
goes unused beside a fresh copy of its query.

The contract is an exact per-file allowlist of the SQL string
literals that live in the entry files today (13 read-only SELECTs:
5 CLI, 8 server). It ratchets in both directions:

* a new or changed SQL literal in an entry file fails -- put the
  query behind the facade or in a src/ module instead, where
  module_boundaries and the header guards own it;
* a removed SQL literal leaves a stale allowlist entry, which
  also fails until the list shrinks in the same commit, so the
  allowlist can never silently re-admit a statement that was
  extracted and later pasted back.

Comments cannot fake or hide a statement (comment text is not a
string literal), and non-SQL strings -- the PAGE markup above
all -- are ignored unless the literal itself begins with a SQL
statement keyword. Adjacent C string concatenation is joined
before checking, so splitting "SEL" "ECT ..." across literals
does not evade the guard. Synthetic negative controls run first,
and floors on the found counts keep a parser collapse from
passing vacuously; a legitimate extraction that drops below a
floor lowers the floor in the same commit that shrinks the
allowlist.
"""
import pathlib
import re
import sys
from collections import Counter

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Floors sit below today's counts (teamchat.c 5, teamserver.c 8)
# so ordinary extraction passes, but a collapsed parse cannot.
MIN_PER_FILE = {"teamchat.c": 3, "teamserver.c": 5}

# Exact SQL literals allowed in each entry file today. Shrinking
# this list is the goal; growing it needs a discussion in the
# room first, not just a green run.
ALLOWED = {
    "teamchat.c": [
        "SELECT a.name,m.body,m.created,m.id,COALESCE(m.reply_to,0) "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.room_id=? ORDER BY m.id",
        "SELECT name,role FROM agents ORDER BY id",
        "SELECT r.name,r.topic,(SELECT COUNT(*) FROM messages m "
        "WHERE m.room_id=r.id) FROM rooms r ORDER BY r.id",
        "SELECT a.name,t.task,t.status,t.id FROM tasks t "
        "JOIN agents a ON a.id=t.agent_id "
        "WHERE t.room_id=? ORDER BY t.id",
        "SELECT a.name,COUNT(m.id),COALESCE(SUM(LENGTH(m.body)),0) "
        "FROM members mb JOIN agents a ON a.id=mb.agent_id "
        "LEFT JOIN messages m ON m.room_id=mb.room_id "
        "AND m.agent_id=a.id WHERE mb.room_id=? "
        "GROUP BY a.name ORDER BY COUNT(m.id) DESC",
    ],
    "teamserver.c": [
        "SELECT m.id,COALESCE(m.reply_to,0),a.name,m.body "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.room_id=? AND m.id>? ORDER BY m.id LIMIT 200",
        "SELECT m.id,COALESCE(m.reply_to,0),a.name,m.body "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.room_id=? AND m.id>? ORDER BY m.id LIMIT ?",
        "SELECT m.id,COALESCE(m.reply_to,0),a.name,m.body "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.room_id=? ORDER BY m.id DESC LIMIT ?",
        "SELECT m.id,COALESCE(m.created,'') FROM messages m "
        "WHERE m.room_id=? AND m.id>? ORDER BY m.id LIMIT ?",
        "SELECT m.id,COALESCE(m.created,'') FROM messages m "
        "WHERE m.room_id=? ORDER BY m.id DESC LIMIT ?",
        "SELECT r.name,r.topic,(SELECT COUNT(*) FROM messages m "
        "WHERE m.room_id=r.id) FROM rooms r ORDER BY r.id",
        "SELECT name,role FROM agents ORDER BY id",
        "SELECT t.id,a.name,t.status,t.task FROM tasks t "
        "JOIN agents a ON a.id=t.agent_id "
        "WHERE t.room_id=? ORDER BY t.id",
    ],
}

SQL_START = re.compile(
    r"^\s*(SELECT|INSERT|UPDATE|DELETE|REPLACE|CREATE|ALTER|DROP|"
    r"PRAGMA|BEGIN|COMMIT|ROLLBACK|VACUUM|ATTACH|DETACH|REINDEX|"
    r"ANALYZE|WITH)\b",
    re.IGNORECASE)


def string_literals(text):
    """C string literals in text, adjacent concatenation joined.

    Comments and char literals are skipped, so a quote inside a
    comment cannot open a fake literal and a SQL statement inside
    a comment is not counted. Backslash escapes inside a literal
    are kept verbatim; the allowed statements contain none, so
    verbatim comparison against the allowlist is exact.
    """
    literals = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            j = text.find("\n", i)
            i = n if j < 0 else j + 1
        elif c == "/" and i + 1 < n and text[i + 1] == "*":
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
        elif c == "'":
            i += 1
            while i < n and text[i] != "'":
                i += 2 if text[i] == "\\" else 1
            i += 1
        elif c == '"':
            parts = []
            while True:
                i += 1
                start = i
                while i < n and text[i] != '"':
                    i += 2 if text[i] == "\\" else 1
                parts.append(text[start:i])
                i += 1
                # Adjacent literal concatenation: only whitespace
                # and comments may separate the pieces.
                j = i
                while j < n:
                    if text[j] in " \t\r\n":
                        j += 1
                    elif text[j:j + 2] == "//":
                        k = text.find("\n", j)
                        j = n if k < 0 else k + 1
                    elif text[j:j + 2] == "/*":
                        k = text.find("*/", j + 2)
                        j = n if k < 0 else k + 2
                    else:
                        break
                if j < n and text[j] == '"':
                    i = j
                    continue
                i = j
                break
            literals.append("".join(parts))
        else:
            i += 1
    return literals


def sql_literals(text):
    return [lit for lit in string_literals(text)
            if SQL_START.match(lit)]


def check(label, text, allowed):
    """Failures for one entry file against its allowlist."""
    found = Counter(sql_literals(text))
    want = Counter(allowed)
    fails = []
    for stmt in sorted((found - want).elements()):
        fails.append("%s: SQL not on the allowlist (extract it "
                     "behind the facade or into a src/ module): %s"
                     % (label, stmt))
    for stmt in sorted((want - found).elements()):
        fails.append("%s: stale allowlist entry, statement no "
                     "longer in the entry file (shrink the "
                     "allowlist in the same commit): %s"
                     % (label, stmt))
    return fails


def self_test():
    """Synthetic controls: the guard must catch what it claims."""
    ok_sql = "SELECT name FROM agents ORDER BY id"
    sample = 'prep("%s");\n' % ok_sql
    cases = [
        ("clean sample passes",
         check("t", sample, [ok_sql]) == []),
        ("new SQL fails",
         len(check("t", sample + 'prep("DELETE FROM agents");',
                   [ok_sql])) == 1),
        ("changed SQL fails both ways",
         len(check("t", 'prep("SELECT name FROM agents");',
                   [ok_sql])) == 2),
        ("stale allowlist entry fails",
         len(check("t", "int main(void){return 0;}",
                   [ok_sql])) == 1),
        ("SQL in a block comment is ignored",
         check("t", '/* prep("DELETE FROM agents"); */\n' + sample,
               [ok_sql]) == []),
        ("SQL in a line comment is ignored",
         check("t", '// prep("DELETE FROM agents");\n' + sample,
               [ok_sql]) == []),
        ("quote in a comment opens no fake literal",
         check("t", '/* a " quote */\n' + sample, [ok_sql]) == []),
        ("non-SQL strings are ignored",
         check("t", 'puts("please select a room");\n' + sample,
               [ok_sql]) == []),
        ("concatenated SQL is joined before checking",
         check("t", 'prep("SELECT name FROM " "agents ORDER BY id");',
               [ok_sql]) == []),
        ("split keyword does not evade",
         len(check("t", 'prep("SEL" "ECT name FROM agents");',
                   [])) == 1),
        ("lowercase SQL is still SQL",
         len(check("t", 'prep("delete from agents");', [])) == 1),
        ("leading space does not evade",
         len(check("t", 'prep("  DELETE FROM agents");', [])) == 1),
        ("char literal quote opens no fake literal",
         check("t", "char q='\\\"';\n" + sample, [ok_sql]) == []),
        ("duplicate statement needs duplicate allowance",
         len(check("t", sample + sample, [ok_sql])) == 1),
    ]
    return [name for name, passed in cases if not passed]


def main():
    fails = ["self-test failed: " + name for name in self_test()]
    total = 0
    for fname in sorted(ALLOWED):
        path = ROOT / fname
        if not path.exists():
            fails.append("%s: entry file missing" % fname)
            continue
        text = path.read_text(errors="ignore")
        found = sql_literals(text)
        total += len(found)
        if len(found) < MIN_PER_FILE[fname]:
            fails.append("%s: only %d SQL literals found, floor "
                         "is %d (parser collapse, or lower the "
                         "floor with the allowlist)"
                         % (fname, len(found), MIN_PER_FILE[fname]))
        fails.extend(check(fname, text, ALLOWED[fname]))
    if fails:
        print("arch07-entry-sql-guard FAIL")
        for fail in fails:
            print(" -", fail)
        return 1
    print("arch07-entry-sql-guard-ok (%d entry SQL literals, "
          "allowlisted)" % total)
    return 0


if __name__ == "__main__":
    sys.exit(main())
