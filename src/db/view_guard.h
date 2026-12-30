/* db view guard module (db-20): read-only unexpected-view
   audit. db.c creates no views at all, and no other guard
   looks for one beyond a view squatting a canonical table
   name: the table/index/unique/fk/notnull/default/trigger/
   extra-index guards each check one declared facet, so a
   hand-added persistent view over the canonical tables --
   a message_feed re-exporting bodies, say, optionally with
   an INSTEAD OF trigger the trigger guard never sees
   because it only audits canonical tables -- passes every
   facet while doctor calls the database healthy. CREATE
   TABLE IF NOT EXISTS also keeps such a view forever;
   nothing in the open path drops it. This module only
   counts; it never creates, drops, or repairs. Caller owns
   the handle. Scope is persistent views in sqlite_master:
   a TEMP view lives in another connection's temp schema,
   is visible only there, and is invisible here by
   construction. */
#ifndef TC_DB_VIEW_GUARD_H
#define TC_DB_VIEW_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_view_guard_check. */
#define TC_DB_VIEW_GUARD_OK       0
#define TC_DB_VIEW_GUARD_EINVAL  (-1)  /* NULL argument       */
#define TC_DB_VIEW_GUARD_ESQLITE (-2)  /* schema query failed */

/* Unlike the facet guards there is no per-table verdict:
   a view is not declared on a table the way a trigger or
   index is, so the audit is one count. The expected state
   is an absence -- zero -- spelled as a count so an
   operator sees how many unexpected views exist, never a
   "present" that could read as good news. */
typedef struct {
    long views;  /* persistent views in sqlite_master */
} tc_db_view_guard;

/* Fill *out with the view count. *out is zeroed first, so
   on failure it reads zero rather than stale data. A
   database with no tables at all reports zero views, not
   an error: absence of the schema is the table guard's
   verdict to give, not this one's. Read-only. */
int tc_db_view_guard_check(sqlite3 *db, tc_db_view_guard *out);

/* Count of unexpected views, or -1 when guard is NULL.
   Zero means no persistent view exists. Each view is one
   problem: two views are two objects db.c never created,
   not one shared fault. */
long tc_db_view_guard_problems(const tc_db_view_guard *guard);

#endif
