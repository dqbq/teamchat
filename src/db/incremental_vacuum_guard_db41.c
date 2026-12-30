/* db incremental-vacuum guard module
   (db-41): see
   incremental_vacuum_guard_db41.h. */
#include "incremental_vacuum_guard_db41.h"
#include <stddef.h>
#include <string.h>

int tc_db_incremental_vacuum_guard_check(
        sqlite3 *db,
        tc_db_incremental_vacuum_guard *out) {
    if (!db || !out)
        return TC_DB_INCREMENTAL_VACUUM_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_file *file = NULL;
    if (sqlite3_file_control(db, "main",
            SQLITE_FCNTL_FILE_POINTER, &file)
            != SQLITE_OK
        || !file || !file->pMethods
        || !file->pMethods->xRead)
        return TC_DB_INCREMENTAL_VACUUM_GUARD_ESQLITE;
    unsigned char hdr[4] = {0, 0, 0, 0};
    if (file->pMethods->xRead(file, hdr,
            (int)sizeof hdr, 64) != SQLITE_OK)
        return TC_DB_INCREMENTAL_VACUUM_GUARD_ESQLITE;
    out->incremental_vacuum =
        ((long)hdr[0] << 24) | ((long)hdr[1] << 16)
        | ((long)hdr[2] << 8) | (long)hdr[3];
    return TC_DB_INCREMENTAL_VACUUM_GUARD_OK;
}

long tc_db_incremental_vacuum_guard_problems(
        const tc_db_incremental_vacuum_guard *guard) {
    if (!guard) return -1;
    return guard->incremental_vacuum
               != TC_DB_INCREMENTAL_VACUUM_EXPECTED
               ? 1 : 0;
}
