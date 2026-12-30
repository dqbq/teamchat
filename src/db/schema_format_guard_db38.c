/* db schema-format guard module
   (db-38): see schema_format_guard_db38.h. */
#include "schema_format_guard_db38.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

int tc_db_schema_format_guard_check(
        sqlite3 *db,
        tc_db_schema_format_guard *out) {
    if (!db || !out)
        return TC_DB_SCHEMA_FORMAT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    const char *path =
        sqlite3_db_filename(db, "main");
    if (!path || !*path)
        return TC_DB_SCHEMA_FORMAT_GUARD_ESQLITE;
    FILE *f = fopen(path, "rb");
    if (!f)
        return TC_DB_SCHEMA_FORMAT_GUARD_ESQLITE;
    unsigned char hdr[4];
    int ok = fseek(f, 44, SEEK_SET) == 0
        && fread(hdr, 1, sizeof hdr, f)
               == sizeof hdr;
    fclose(f);
    if (!ok)
        return TC_DB_SCHEMA_FORMAT_GUARD_ESQLITE;
    out->schema_format =
        ((long)hdr[0] << 24) | ((long)hdr[1] << 16)
        | ((long)hdr[2] << 8) | (long)hdr[3];
    return TC_DB_SCHEMA_FORMAT_GUARD_OK;
}

long tc_db_schema_format_guard_problems(
        const tc_db_schema_format_guard *guard) {
    if (!guard) return -1;
    return guard->schema_format
               != TC_DB_SCHEMA_FORMAT_EXPECTED ? 1 : 0;
}
