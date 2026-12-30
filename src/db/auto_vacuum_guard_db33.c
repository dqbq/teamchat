/* db auto-vacuum guard module (db-33): see
   auto_vacuum_guard_db33.h. */
#include "auto_vacuum_guard_db33.h"
#include <stddef.h>
#include <string.h>

int tc_db_auto_vacuum_guard_check(
        sqlite3 *db, tc_db_auto_vacuum_guard *out) {
    if (!db || !out)
        return TC_DB_AUTO_VACUUM_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, "PRAGMA auto_vacuum",
                           -1, &st, NULL) != SQLITE_OK)
        return TC_DB_AUTO_VACUUM_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW)
        out->auto_vacuum = sqlite3_column_int(st, 0);
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW) {
        memset(out, 0, sizeof *out);
        return TC_DB_AUTO_VACUUM_GUARD_ESQLITE;
    }
    return TC_DB_AUTO_VACUUM_GUARD_OK;
}

long tc_db_auto_vacuum_guard_problems(
        const tc_db_auto_vacuum_guard *guard) {
    if (!guard) return -1;
    return guard->auto_vacuum
               != TC_DB_AUTO_VACUUM_NONE ? 1 : 0;
}
