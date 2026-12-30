/* db null-created guard module
   (db-58): read-only audit of the
   created columns for a stored
   NULL -- agents, rooms, tasks
   and messages. db.c stamps every
   created by the
   CURRENT_TIMESTAMP default and
   no write edge sets one, so a
   row teamchat itself writes
   always carries its birth stamp.
   But created is declared
   nullable (extra-notnull db-45
   refuses tightening it) and an
   explicit NULL beats a DEFAULT:
   a foreign writer can store
   created=NULL in any of the
   four tables and every facet
   before this one passes -- the
   default guard reads only the
   declared dflt_value, the
   notnull guard scopes role,
   topic, task and body, text
   storage db-48 allows typeof
   null, and the stamp facets
   db-53/55/56/57 all skip a NULL
   deferring to verdicts that
   never read the stored value,
   while integrity, FK, orphan,
   unique and table facets pass.
   Doctor calls the database
   healthy while readers
   COALESCE the stamp to '' and
   created ordering and ageing
   silently lose when the row was
   born. This module counts
   created IS NULL per table and
   refuses any. It only reports;
   it never creates, deletes, or
   repairs. Caller owns the
   handle. Scope is the stored
   NULL alone: a malformed stamp
   is db-53's verdict, a
   blob/integer/real is db-48's
   storage-class verdict, '' is
   db-49/db-53's, and a missing
   parent row is the orphan/FK
   verdict, so all are skipped
   here. Members has no created
   column. */
#ifndef TC_DB_NULL_CREATED_GUARD_DB58_H
#define TC_DB_NULL_CREATED_GUARD_DB58_H
#include <sqlite3.h>

/* Return codes for
   tc_db_null_created_guard_check. */
#define TC_DB_NULL_CREATED_GUARD_OK 0
#define TC_DB_NULL_CREATED_GUARD_EINVAL (-1)
#define TC_DB_NULL_CREATED_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   created-parent guard there is
   no PRESENT: the expected state
   is an absence, spelled CLEAN
   so an operator never reads
   "present" as good news about
   a row with no birth stamp. */
#define TC_DB_NULL_CREATED_CLEAN 1
#define TC_DB_NULL_CREATED_MISSING 0
#define TC_DB_NULL_CREATED_WRONG (-1)

/* Verdict for each table carrying
   a created column. CLEAN means
   no row stores created NULL.
   WRONG is a view, a table
   missing a readable created
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it
   clean), or a row whose created
   is NULL. MISSING is no object
   with the table's name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_null_created_guard;

/* Fill *out with the verdicts.
   *out is zeroed first, so on
   failure every table reads
   MISSING rather than stale
   data. A database missing the
   tables entirely reports all
   MISSING, not an error.
   Read-only. */
int tc_db_null_created_guard_check(
        sqlite3 *db,
        tc_db_null_created_guard *out);

/* Count of tables not CLEAN, or
   -1 when guard is NULL. Zero
   means every row carries the
   birth stamp db.c stamps, so
   created ordering and ages stay
   honest. */
long tc_db_null_created_guard_problems(
        const tc_db_null_created_guard *guard);

#endif
