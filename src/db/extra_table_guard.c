/* db extra-table guard module (db-21): see
   extra_table_guard.h. */
#include "extra_table_guard.h"
#include <stddef.h>
#include <string.h>

/* The query is a fixed literal: nothing here is taken
   from the database under audit, and no table name or
   SQL text is ever read back, let alone executed --
   counting rows in sqlite_master cannot fire anything
   hung on an extra table. The canonical five are named
   with COLLATE NOCASE because SQLite resolves table
   names case-insensitively: a table created as AGENTS
   is the canonical table, not an extra one (its shape
   is the table guard's verdict). substr(name,1,7)
   excludes SQLite's reserved sqlite_ prefix, which no
   CREATE TABLE may claim, so only internal tables such
   as sqlite_sequence are kept out of the count. */

int tc_db_extra_table_guard_check(
    sqlite3 *db, tc_db_extra_table_guard *out) {
    if (!db || !out) return TC_DB_EXTRA_TABLE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT COUNT(*) FROM sqlite_master"
            " WHERE type='table'"
            " AND substr(name,1,7)<>'sqlite_'"
            " AND name COLLATE NOCASE NOT IN"
            " ('agents','rooms','members','tasks',"
            "'messages')",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_EXTRA_TABLE_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    long count = (rc == SQLITE_ROW)
        ? (long)sqlite3_column_int64(st, 0)
        : -1;
    sqlite3_finalize(st);
    if (count < 0) {
        memset(out, 0, sizeof *out);
        return TC_DB_EXTRA_TABLE_GUARD_ESQLITE;
    }
    out->tables = count;
    return TC_DB_EXTRA_TABLE_GUARD_OK;
}

long tc_db_extra_table_guard_problems(
    const tc_db_extra_table_guard *guard) {
    if (!guard) return -1;
    return guard->tables;
}
