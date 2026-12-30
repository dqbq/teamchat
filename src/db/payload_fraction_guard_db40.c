/* db payload-fraction guard module
   (db-40): see
   payload_fraction_guard_db40.h. */
#include "payload_fraction_guard_db40.h"
#include <stddef.h>
#include <string.h>

int tc_db_payload_fraction_guard_check(
        sqlite3 *db,
        tc_db_payload_fraction_guard *out) {
    if (!db || !out)
        return TC_DB_PAYLOAD_FRACTION_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_file *file = NULL;
    if (sqlite3_file_control(db, "main",
            SQLITE_FCNTL_FILE_POINTER, &file)
            != SQLITE_OK
        || !file || !file->pMethods
        || !file->pMethods->xRead)
        return TC_DB_PAYLOAD_FRACTION_GUARD_ESQLITE;
    unsigned char hdr[3] = {0};
    if (file->pMethods->xRead(file, hdr,
            (int)sizeof hdr, 21) != SQLITE_OK)
        return TC_DB_PAYLOAD_FRACTION_GUARD_ESQLITE;
    out->max_fraction = hdr[0];
    out->min_fraction = hdr[1];
    out->leaf_fraction = hdr[2];
    return TC_DB_PAYLOAD_FRACTION_GUARD_OK;
}

long tc_db_payload_fraction_guard_problems(
        const tc_db_payload_fraction_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->max_fraction
            != TC_DB_MAX_PAYLOAD_FRACTION_EXPECTED)
        n++;
    if (guard->min_fraction
            != TC_DB_MIN_PAYLOAD_FRACTION_EXPECTED)
        n++;
    if (guard->leaf_fraction
            != TC_DB_LEAF_PAYLOAD_FRACTION_EXPECTED)
        n++;
    return n;
}
