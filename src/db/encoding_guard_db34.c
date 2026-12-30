/* db encoding guard module (db-34): see
   encoding_guard_db34.h. */
#include "encoding_guard_db34.h"
#include <stddef.h>
#include <string.h>

int tc_db_encoding_guard_check(
        sqlite3 *db, tc_db_encoding_guard *out) {
    if (!db || !out)
        return TC_DB_ENCODING_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, "PRAGMA encoding",
                           -1, &st, NULL) != SQLITE_OK)
        return TC_DB_ENCODING_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        const unsigned char *enc =
            sqlite3_column_text(st, 0);
        size_t n = enc ? strlen((const char *)enc) : 0;
        if (n >= sizeof out->encoding)
            n = sizeof out->encoding - 1;
        if (n) memcpy(out->encoding, enc, n);
        out->encoding[n] = '\0';
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW) {
        memset(out, 0, sizeof *out);
        return TC_DB_ENCODING_GUARD_ESQLITE;
    }
    return TC_DB_ENCODING_GUARD_OK;
}

long tc_db_encoding_guard_problems(
        const tc_db_encoding_guard *guard) {
    if (!guard) return -1;
    return strcmp(guard->encoding,
                  TC_DB_ENCODING_UTF8) != 0 ? 1 : 0;
}
