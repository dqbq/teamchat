/* db trigger guard module (db-18): read-only unexpected-
   trigger audit. db.c creates no triggers at all, and no
   other guard looks for one: the table/index/unique/fk/
   notnull/default guards each check one declared facet, so
   a hand-added persistent trigger on a canonical table --
   rewriting a message body after insert, say, or silently
   deleting rows -- passes every facet while doctor calls
   the database healthy. CREATE TABLE IF NOT EXISTS also
   keeps such a trigger forever; nothing in the open path
   drops it. This module only reports; it never creates,
   drops, or repairs. Caller owns the handle. Scope is
   persistent triggers in sqlite_master: a TEMP trigger
   lives in another connection's temp schema, fires only
   there, and is invisible here by construction. */
#ifndef TC_DB_TRIGGER_GUARD_H
#define TC_DB_TRIGGER_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_trigger_guard_check. */
#define TC_DB_TRIGGER_GUARD_OK       0
#define TC_DB_TRIGGER_GUARD_EINVAL  (-1)  /* NULL argument       */
#define TC_DB_TRIGGER_GUARD_ESQLITE (-2)  /* schema query failed */

/* Per-table verdicts. Unlike the facet guards there is no
   PRESENT: the expected state is an absence, spelled CLEAN
   so an operator never reads "present" as good news about
   a trigger. */
#define TC_DB_TRIGGER_CLEAN   1  /* real table, zero triggers   */
#define TC_DB_TRIGGER_MISSING 0  /* no object with that name    */
#define TC_DB_TRIGGER_WRONG  (-1) /* view, or >=1 trigger on it */

/* Verdict for each table db.c is responsible for creating.
   WRONG covers a same-name view too: a view is not the
   table db.c intends, and an INSTEAD OF trigger on it can
   intercept writes exactly like a table trigger. Triggers
   on unrelated tables are not this guard's concern and do
   not taint these verdicts. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_trigger_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every table reads MISSING rather than stale data.
   A database missing the tables entirely reports all
   MISSING, not an error. Read-only. */
int tc_db_trigger_guard_check(sqlite3 *db,
                              tc_db_trigger_guard *out);

/* Count of tables not CLEAN, or -1 when guard is NULL.
   Zero means no canonical table carries a trigger. */
long tc_db_trigger_guard_problems(const tc_db_trigger_guard *guard);

#endif
