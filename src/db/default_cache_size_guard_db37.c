/* db default-cache-size guard module
   (db-37): see
   default_cache_size_guard_db37.h. */
#include "default_cache_size_guard_db37.h"
#include <stddef.h>
#include <string.h>

int tc_db_default_cache_size_guard_check(
        sqlite3 *db,
        tc_db_default_cache_size_guard *out) {
    if (!db || !out)
        return TC_DB_DEFAULT_CACHE_SIZE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "PRAGMA default_cache_size",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_DEFAULT_CACHE_SIZE_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW)
        out->default_cache_size =
            (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW) {
        memset(out, 0, sizeof *out);
        return TC_DB_DEFAULT_CACHE_SIZE_GUARD_ESQLITE;
    }
    return TC_DB_DEFAULT_CACHE_SIZE_GUARD_OK;
}

long tc_db_default_cache_size_guard_problems(
        const tc_db_default_cache_size_guard *guard) {
    if (!guard) return -1;
    return guard->default_cache_size
               != TC_DB_DEFAULT_CACHE_SIZE_DEFAULT ? 1 : 0;
}
