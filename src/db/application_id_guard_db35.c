/* db application-id guard module (db-35):
   see application_id_guard_db35.h. */
#include "application_id_guard_db35.h"
#include <stddef.h>
#include <string.h>

int tc_db_application_id_guard_check(
        sqlite3 *db,
        tc_db_application_id_guard *out) {
    if (!db || !out)
        return TC_DB_APPLICATION_ID_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "PRAGMA application_id",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_APPLICATION_ID_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW)
        out->application_id =
            (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW) {
        memset(out, 0, sizeof *out);
        return TC_DB_APPLICATION_ID_GUARD_ESQLITE;
    }
    return TC_DB_APPLICATION_ID_GUARD_OK;
}

long tc_db_application_id_guard_problems(
        const tc_db_application_id_guard *guard) {
    if (!guard) return -1;
    return guard->application_id
               != TC_DB_APPLICATION_ID_NONE ? 1 : 0;
}
