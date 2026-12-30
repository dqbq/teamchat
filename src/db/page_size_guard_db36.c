/* db page-size guard module (db-36):
   see page_size_guard_db36.h. */
#include "page_size_guard_db36.h"
#include <stddef.h>
#include <string.h>

int tc_db_page_size_guard_check(
        sqlite3 *db,
        tc_db_page_size_guard *out) {
    if (!db || !out)
        return TC_DB_PAGE_SIZE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "PRAGMA page_size",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_PAGE_SIZE_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW)
        out->page_size =
            (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW) {
        memset(out, 0, sizeof *out);
        return TC_DB_PAGE_SIZE_GUARD_ESQLITE;
    }
    return TC_DB_PAGE_SIZE_GUARD_OK;
}

long tc_db_page_size_guard_problems(
        const tc_db_page_size_guard *guard) {
    if (!guard) return -1;
    return guard->page_size
               != TC_DB_PAGE_SIZE_DEFAULT ? 1 : 0;
}
