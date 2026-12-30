/* db unique guard module (db-03): read-only name-identity audit.
   db.c declares agents.name and rooms.name TEXT UNIQUE NOT NULL:
   that pair is what makes a name identify one agent or room.
   CREATE TABLE IF NOT EXISTS silently keeps a pre-existing table
   declared without it, and the table guard checks only column
   name/type/pk -- so a hand-edited database can hold duplicate
   (or repeated NULL) names while every other guard reads clean,
   and lookups by name then pick an arbitrary row. The index
   guard audits only the three named indexes, never the
   autoindexes a UNIQUE column creates. This module only
   reports; it never creates, alters, or repairs. Caller owns
   the handle. */
#ifndef TC_DB_UNIQUE_GUARD_H
#define TC_DB_UNIQUE_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_unique_guard_check. */
#define TC_DB_UNIQUE_GUARD_OK       0
#define TC_DB_UNIQUE_GUARD_EINVAL  (-1)  /* NULL argument        */
#define TC_DB_UNIQUE_GUARD_ESQLITE (-2)  /* pragma query failed  */

/* Per-table verdicts. */
#define TC_DB_UNIQUE_PRESENT  1  /* name UNIQUE NOT NULL, exact */
#define TC_DB_UNIQUE_MISSING  0  /* no object with that name    */
#define TC_DB_UNIQUE_WRONG   (-1) /* view, or constraint differs */

/* Verdict for each table whose name db.c makes an identity.
   PRESENT means exactly one column-declared UNIQUE constraint
   (origin 'u' in PRAGMA index_list) on the single column name
   with BINARY collation, and name declared NOT NULL. A
   separately created CREATE UNIQUE INDEX (origin 'c') reads
   WRONG, not PRESENT: it enforces uniqueness today but can be
   dropped without touching the table, so it is not the
   declaration db.c makes and the guard must not false-reassure
   on it. UNIQUE without NOT NULL also reads WRONG: SQLite
   treats NULLs as distinct, so repeated NULL names would
   still slip past a bare UNIQUE. */
typedef struct {
    int agents_name;
    int rooms_name;
} tc_db_unique_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every table reads MISSING rather than stale data.
   A database missing the tables entirely reports all MISSING,
   not an error: the guard answers "are the name constraints
   right", and absent tables mean they are not. Read-only. */
int tc_db_unique_guard_check(sqlite3 *db, tc_db_unique_guard *out);

/* Count of tables not PRESENT, or -1 when guard is NULL.
   Zero means every name identity is exactly as db.c intends. */
long tc_db_unique_guard_problems(const tc_db_unique_guard *guard);

#endif
