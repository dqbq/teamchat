/* db version-valid-for guard module
   (db-40): see
   version_valid_for_guard_db40.h. */
#include "version_valid_for_guard_db40.h"
#include <stddef.h>
#include <string.h>

static long header_u32(const unsigned char *p) {
    return ((long)p[0] << 24) | ((long)p[1] << 16)
         | ((long)p[2] << 8) | (long)p[3];
}

int tc_db_version_valid_for_guard_check(
        sqlite3 *db,
        tc_db_version_valid_for_guard *out) {
    if (!db || !out)
        return TC_DB_VERSION_VALID_FOR_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_file *file = NULL;
    if (sqlite3_file_control(db, "main",
            SQLITE_FCNTL_FILE_POINTER, &file)
            != SQLITE_OK
        || !file || !file->pMethods
        || !file->pMethods->xRead)
        return TC_DB_VERSION_VALID_FOR_GUARD_ESQLITE;
    unsigned char hdr[4] = {0};
    if (file->pMethods->xRead(file, hdr,
            (int)sizeof hdr, 24) != SQLITE_OK)
        return TC_DB_VERSION_VALID_FOR_GUARD_ESQLITE;
    out->change_counter = header_u32(hdr);
    if (file->pMethods->xRead(file, hdr,
            (int)sizeof hdr, 92) != SQLITE_OK)
        return TC_DB_VERSION_VALID_FOR_GUARD_ESQLITE;
    out->version_valid_for = header_u32(hdr);
    return TC_DB_VERSION_VALID_FOR_GUARD_OK;
}

long tc_db_version_valid_for_guard_problems(
        const tc_db_version_valid_for_guard *guard) {
    if (!guard) return -1;
    return guard->change_counter
               != guard->version_valid_for
               ? 1 : 0;
}
