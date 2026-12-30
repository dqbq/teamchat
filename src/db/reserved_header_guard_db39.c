/* db reserved-header guard module
   (db-39): see reserved_header_guard_db39.h. */
#include "reserved_header_guard_db39.h"
#include <stddef.h>
#include <string.h>

int tc_db_reserved_header_guard_check(
        sqlite3 *db,
        tc_db_reserved_header_guard *out) {
    if (!db || !out)
        return TC_DB_RESERVED_HEADER_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_file *file = NULL;
    if (sqlite3_file_control(db, "main",
            SQLITE_FCNTL_FILE_POINTER, &file)
            != SQLITE_OK
        || !file || !file->pMethods
        || !file->pMethods->xRead)
        return TC_DB_RESERVED_HEADER_GUARD_ESQLITE;
    unsigned char hdr[20] = {0};
    if (file->pMethods->xRead(file, hdr,
            (int)sizeof hdr, 72) != SQLITE_OK)
        return TC_DB_RESERVED_HEADER_GUARD_ESQLITE;
    long zero = 0;
    for (size_t i = 0; i < sizeof hdr; i++)
        if (hdr[i] == 0) zero++;
    out->zero_bytes = zero;
    return TC_DB_RESERVED_HEADER_GUARD_OK;
}

long tc_db_reserved_header_guard_problems(
        const tc_db_reserved_header_guard *guard) {
    if (!guard) return -1;
    return guard->zero_bytes
               != TC_DB_RESERVED_HEADER_ZERO_EXPECTED
               ? 1 : 0;
}
