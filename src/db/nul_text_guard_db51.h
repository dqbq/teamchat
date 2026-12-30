/* db nul-text guard module
   (db-51): read-only embedded-NUL
   audit of the canonical TEXT
   columns. db.c declares eleven
   of them -- agents
   name/role/created, rooms
   name/topic/created, tasks
   task/status/created, messages
   body/created -- and every write
   this binary makes binds a C
   string, so no value it stores
   can carry a NUL byte: the form
   decoder even keeps %00 literal
   for exactly this reason
   (src/api/form.h). But the
   tables are not STRICT and
   SQLite TEXT values may hold
   U+0000: a foreign writer can
   store 'alice'||char(0)||'x' as
   an agent name, and typeof
   still reports 'text' (db-48
   clean), it is not '' (db-49
   clean), and U+0000 is valid
   UTF-8 (db-50 clean), while
   unique, notnull, declaration,
   integrity, FK and orphan
   facets all pass. Doctor calls
   the database healthy while
   every C-string reader --
   listings, JSON escaping,
   lookups -- truncates the value
   at the NUL: two distinct
   stored names differing only
   past a NUL collapse to one
   visible identity, and neither
   stored name is reachable by
   any lookup a caller can type.
   This module reads each present
   TEXT value by byte length and
   refuses any holding a NUL
   byte. It only reports; it
   never creates, deletes, or
   repairs. Caller owns the
   handle. Scope is present text
   values only: NULL is an
   absence for the notnull/
   default verdicts, a blob/
   integer/real is db-48's
   storage-class verdict, '' is
   db-49's verdict and invalid
   UTF-8 without a NUL is
   db-50's, so all are clean
   here. Members has no TEXT
   column. */
#ifndef TC_DB_NUL_TEXT_GUARD_DB51_H
#define TC_DB_NUL_TEXT_GUARD_DB51_H
#include <sqlite3.h>

/* Return codes for
   tc_db_nul_text_guard_check. */
#define TC_DB_NUL_TEXT_GUARD_OK 0
#define TC_DB_NUL_TEXT_GUARD_EINVAL (-1)
#define TC_DB_NUL_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   utf8-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so
   an operator never reads
   "present" as good news about
   bytes no write edge admits. */
#define TC_DB_NUL_TEXT_CLEAN 1
#define TC_DB_NUL_TEXT_MISSING 0
#define TC_DB_NUL_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present text value
   in its TEXT columns holds a
   NUL byte. WRONG is a view, a
   table missing a readable TEXT
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it
   clean), or a row holding a
   NUL in a TEXT column. MISSING
   is no object with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_nul_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_nul_text_guard_check(
        sqlite3 *db,
        tc_db_nul_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   NUL byte, so no reader
   truncates a stored value. */
long tc_db_nul_text_guard_problems(
        const tc_db_nul_text_guard *guard);

#endif
