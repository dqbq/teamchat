/* db view guard module (db-20): see view_guard.h. */
#include "view_guard.h"
#include <stddef.h>
#include <string.h>

/* The query is a fixed literal: nothing here is taken
   from the database under audit, and no view name or SQL
   text is ever read back, let alone executed -- counting
   rows in sqlite_master cannot fire a view's SELECT or
   an INSTEAD OF trigger hung on it. Internal sqlite_*
   objects are tables/indexes, never views, so no name
   filter is needed to keep SQLite's own bookkeeping out
   of the count. */

int tc_db_view_guard_check(sqlite3 *db, tc_db_view_guard *out) {
    if (!db || !out) return TC_DB_VIEW_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT COUNT(*) FROM sqlite_master"
            " WHERE type='view'",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_VIEW_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    long count = (rc == SQLITE_ROW)
        ? (long)sqlite3_column_int64(st, 0)
        : -1;
    sqlite3_finalize(st);
    if (count < 0) {
        memset(out, 0, sizeof *out);
        return TC_DB_VIEW_GUARD_ESQLITE;
    }
    out->views = count;
    return TC_DB_VIEW_GUARD_OK;
}

long tc_db_view_guard_problems(const tc_db_view_guard *guard) {
    if (!guard) return -1;
    return guard->views;
}
