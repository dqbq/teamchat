/* db stat-table guard module
   (db-42): see
   stat_table_guard_db42.h. */
#include "stat_table_guard_db42.h"
#include <stddef.h>
#include <string.h>

int tc_db_stat_table_guard_check(
        sqlite3 *db,
        tc_db_stat_table_guard *out) {
    if (!db || !out)
        return TC_DB_STAT_TABLE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT count(*) FROM sqlite_master"
            " WHERE type='table'"
            " AND lower(name) IN"
            " ('sqlite_stat1','sqlite_stat4')",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_STAT_TABLE_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW)
        out->stat_tables =
            (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return rc == SQLITE_ROW
               ? TC_DB_STAT_TABLE_GUARD_OK
               : TC_DB_STAT_TABLE_GUARD_ESQLITE;
}

long tc_db_stat_table_guard_problems(
        const tc_db_stat_table_guard *guard) {
    if (!guard) return -1;
    return guard->stat_tables;
}
