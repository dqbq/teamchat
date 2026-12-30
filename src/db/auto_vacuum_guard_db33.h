/* db auto-vacuum guard module (db-33):
   read-only unexpected-auto-vacuum audit.
   db.c never sets PRAGMA auto_vacuum, so a
   database it creates keeps SQLite's default
   NONE (0): freed pages go to the freelist
   for reuse, the file never carries
   pointer-map pages, and space returns to
   the OS only on an explicit VACUUM. No
   other guard looks at the setting: the
   pragma guard (db-01) reads the four
   per-connection settings db.c applies at
   open (journal_mode, busy_timeout,
   synchronous, foreign_keys) and not this
   persistent header field, and every schema
   facet guard reads tables, indexes or
   triggers, none of which auto-vacuum
   disturbs. So a database hand-converted
   with PRAGMA auto_vacuum=INCREMENTAL (or
   FULL) followed by VACUUM passes every
   facet while its storage behaviour silently
   changes: pointer-map pages tax every
   write, FULL truncates the file at every
   commit, and INCREMENTAL expects periodic
   incremental_vacuum calls nothing in this
   codebase ever makes. The open path never
   resets it -- changing auto-vacuum on an
   existing database takes a VACUUM db.c
   does not run -- so the drift is permanent
   until an operator is told. SQLite exposes
   the fact directly as PRAGMA auto_vacuum
   (0=NONE, 1=FULL, 2=INCREMENTAL), so this
   module reads that one value: no header
   parsing, no stored-text scan. It only
   reports; it never sets the pragma, vacuums
   or repairs. Caller owns the handle. */
#ifndef TC_DB_AUTO_VACUUM_GUARD_DB33_H
#define TC_DB_AUTO_VACUUM_GUARD_DB33_H
#include <sqlite3.h>

/* Return codes for
   tc_db_auto_vacuum_guard_check. */
#define TC_DB_AUTO_VACUUM_GUARD_OK       0
#define TC_DB_AUTO_VACUUM_GUARD_EINVAL  (-1)
#define TC_DB_AUTO_VACUUM_GUARD_ESQLITE (-2)

/* auto_vacuum values as SQLite reports them.
   NONE is the only mode db.c leaves behind;
   FULL and INCREMENTAL are both drift, and
   any other value is drift SQLite has not
   named yet. */
#define TC_DB_AUTO_VACUUM_NONE        0
#define TC_DB_AUTO_VACUUM_FULL        1
#define TC_DB_AUTO_VACUUM_INCREMENTAL 2

typedef struct {
    int auto_vacuum;
} tc_db_auto_vacuum_guard;

/* Fill *out with the database's auto_vacuum
   mode. *out is zeroed first, so on failure
   it reads NONE rather than stale data.
   Read-only: the no-argument PRAGMA form
   only queries. */
int tc_db_auto_vacuum_guard_check(
        sqlite3 *db, tc_db_auto_vacuum_guard *out);

/* 1 when the mode is not NONE, 0 when it is,
   or -1 when guard is NULL. */
long tc_db_auto_vacuum_guard_problems(
        const tc_db_auto_vacuum_guard *guard);

#endif
