/* db reserved-space guard module
   (db-40): see
   reserved_space_guard_db40.h. */
#include "reserved_space_guard_db40.h"
#include <stddef.h>
#include <string.h>

int tc_db_reserved_space_guard_check(
        sqlite3 *db,
        tc_db_reserved_space_guard *out) {
    if (!db || !out)
        return TC_DB_RESERVED_SPACE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_file *file = NULL;
    if (sqlite3_file_control(db, "main",
            SQLITE_FCNTL_FILE_POINTER, &file)
            != SQLITE_OK
        || !file || !file->pMethods
        || !file->pMethods->xRead)
        return TC_DB_RESERVED_SPACE_GUARD_ESQLITE;
    unsigned char hdr[1] = {0};
    if (file->pMethods->xRead(file, hdr,
            (int)sizeof hdr, 20) != SQLITE_OK)
        return TC_DB_RESERVED_SPACE_GUARD_ESQLITE;
    out->reserved_space = hdr[0];
    return TC_DB_RESERVED_SPACE_GUARD_OK;
}

long tc_db_reserved_space_guard_problems(
        const tc_db_reserved_space_guard *guard) {
    if (!guard) return -1;
    return guard->reserved_space
               != TC_DB_RESERVED_SPACE_EXPECTED
               ? 1 : 0;
}
