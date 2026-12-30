/* db extra-table guard module (db-21): read-only
   unexpected-table audit. db.c creates exactly five
   tables (agents, rooms, members, tasks, messages), and
   the table guard proves those five exact -- but no
   guard counts a sixth: a hand-added persistent table,
   a shadow copy of messages or a staging table carrying
   bodies, passes every facet (table/index/unique/fk/
   notnull/default/trigger/extra-index/view guards each
   check a declared facet or another object type) while
   doctor calls the database healthy, and nothing in the
   open path ever drops it. This module only counts; it
   never creates, drops, or repairs. Caller owns the
   handle. Scope is persistent tables in sqlite_master:
   a TEMP table lives in another connection's temp
   schema, is visible only there, and is invisible here
   by construction. SQLite's own sqlite_* tables
   (sqlite_sequence from an AUTOINCREMENT column, say)
   are internal bookkeeping, not tables anyone added,
   and are excluded; a virtual table and its shadow
   tables are type='table' rows db.c never created and
   each counts. */
#ifndef TC_DB_EXTRA_TABLE_GUARD_H
#define TC_DB_EXTRA_TABLE_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_extra_table_guard_check. */
#define TC_DB_EXTRA_TABLE_GUARD_OK       0
#define TC_DB_EXTRA_TABLE_GUARD_EINVAL  (-1)  /* NULL arg */
#define TC_DB_EXTRA_TABLE_GUARD_ESQLITE (-2)  /* query    */

/* Like the view guard there is no per-table verdict: an
   extra table is by definition not one of the canonical
   five, so the audit is one count. The expected state
   is an absence -- zero -- spelled as a count so an
   operator sees how many unexpected tables exist, never
   a "present" that could read as good news. */
typedef struct {
    long tables;  /* persistent non-canonical tables */
} tc_db_extra_table_guard;

/* Fill *out with the extra-table count. *out is zeroed
   first, so on failure it reads zero rather than stale
   data. A database with no tables at all reports zero
   extra tables, not an error: absence of the schema is
   the table guard's verdict to give, not this one's.
   Canonical names match case-insensitively, as SQLite
   itself resolves them. Read-only. */
int tc_db_extra_table_guard_check(sqlite3 *db,
                                  tc_db_extra_table_guard *out);

/* Count of unexpected tables, or -1 when guard is NULL.
   Zero means only the canonical five (and SQLite's own
   internal tables) exist. Each extra table is one
   problem: two are two objects db.c never created, not
   one shared fault. */
long tc_db_extra_table_guard_problems(
    const tc_db_extra_table_guard *guard);

#endif
