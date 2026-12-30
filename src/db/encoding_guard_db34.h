/* db encoding guard module (db-34):
   read-only unexpected-encoding audit.
   db.c never sets PRAGMA encoding, so a
   database it creates keeps SQLite's default
   UTF-8 text encoding. No other guard looks
   at the setting: the pragma guard (db-01)
   reads the four per-connection settings
   db.c applies at open (journal_mode,
   busy_timeout, synchronous, foreign_keys)
   and not this persistent header field, the
   auto-vacuum guard (db-33) reads only
   auto_vacuum, and every schema facet guard
   reads tables, indexes or triggers through
   sqlite3_column_text, which transcodes to
   UTF-8 whatever the file encoding is. So a
   database created as UTF-16le or UTF-16be
   (the encoding is chosen before the first
   table exists, e.g. a hand-made file the
   schema is then created or copied into)
   passes every facet while all stored text
   silently takes the UTF-16 form nothing in
   this codebase ever asks for. The open
   path never resets it -- the set form of
   PRAGMA encoding only picks the encoding
   of a database not yet created, an existing
   file keeps its own -- so the drift is
   permanent until an operator is told and
   the database is rebuilt. SQLite exposes
   the fact directly as PRAGMA encoding
   ("UTF-8", "UTF-16le" or "UTF-16be"), so
   this module reads that one value: no
   header parsing, no stored-text scan. It
   only reports; it never sets the pragma
   or rebuilds. Caller owns the handle. */
#ifndef TC_DB_ENCODING_GUARD_DB34_H
#define TC_DB_ENCODING_GUARD_DB34_H
#include <sqlite3.h>

/* Return codes for
   tc_db_encoding_guard_check. */
#define TC_DB_ENCODING_GUARD_OK       0
#define TC_DB_ENCODING_GUARD_EINVAL  (-1)
#define TC_DB_ENCODING_GUARD_ESQLITE (-2)

/* The only encoding db.c leaves behind;
   UTF-16le and UTF-16be are both drift,
   and any other value is drift SQLite has
   not named yet. */
#define TC_DB_ENCODING_UTF8 "UTF-8"

typedef struct {
    char encoding[16];
} tc_db_encoding_guard;

/* Fill *out with the database's text
   encoding as SQLite reports it, truncated
   to fit and NUL-terminated. *out is zeroed
   first, so on failure it reads empty rather
   than stale data. Read-only: the
   no-argument PRAGMA form only queries. */
int tc_db_encoding_guard_check(
        sqlite3 *db, tc_db_encoding_guard *out);

/* 1 when the encoding is not UTF-8, 0 when
   it is, or -1 when guard is NULL. */
long tc_db_encoding_guard_problems(
        const tc_db_encoding_guard *guard);

#endif
