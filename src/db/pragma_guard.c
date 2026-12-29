/* db pragma guard module (db-01): see pragma_guard.h. */
#include "pragma_guard.h"
#include <stddef.h>
#include <string.h>

/* Every pragma string below is a fixed literal; no identifier
   or value is ever taken from caller input. */

/* One integer pragma. Each of these returns exactly one row
   with one integer column on any open connection. */
static int pragma_int(sqlite3 *db, const char *sql, long *out) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_PRAGMA_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW)
        *out = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return rc == SQLITE_ROW ? TC_DB_PRAGMA_GUARD_OK
                            : TC_DB_PRAGMA_GUARD_ESQLITE;
}

/* journal_mode is the one text-valued pragma audited here. */
static int pragma_journal_mode(sqlite3 *db, char *out, size_t cap) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, "PRAGMA journal_mode", -1, &st, NULL)
            != SQLITE_OK)
        return TC_DB_PRAGMA_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        const unsigned char *mode = sqlite3_column_text(st, 0);
        size_t n = mode ? strlen((const char *)mode) : 0;
        if (n >= cap) n = cap - 1;
        if (n) memcpy(out, mode, n);
        out[n] = '\0';
    }
    sqlite3_finalize(st);
    return rc == SQLITE_ROW ? TC_DB_PRAGMA_GUARD_OK
                            : TC_DB_PRAGMA_GUARD_ESQLITE;
}

int tc_db_pragma_guard_check(sqlite3 *db, tc_db_pragma_guard *out) {
    if (!db || !out) return TC_DB_PRAGMA_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    long synchronous = 0, foreign_keys = 0;
    if (pragma_journal_mode(db, out->journal_mode,
                            sizeof out->journal_mode)
            != TC_DB_PRAGMA_GUARD_OK
        || pragma_int(db, "PRAGMA busy_timeout",
                      &out->busy_timeout_ms)
            != TC_DB_PRAGMA_GUARD_OK
        || pragma_int(db, "PRAGMA synchronous", &synchronous)
            != TC_DB_PRAGMA_GUARD_OK
        || pragma_int(db, "PRAGMA foreign_keys", &foreign_keys)
            != TC_DB_PRAGMA_GUARD_OK) {
        memset(out, 0, sizeof *out);
        return TC_DB_PRAGMA_GUARD_ESQLITE;
    }
    out->synchronous = (int)synchronous;
    out->foreign_keys = (int)foreign_keys;
    return TC_DB_PRAGMA_GUARD_OK;
}

long tc_db_pragma_guard_problems(const tc_db_pragma_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (strcmp(guard->journal_mode, "wal") != 0) n++;
    if (guard->busy_timeout_ms < 5000) n++;
    if (guard->synchronous < TC_DB_SYNC_NORMAL) n++;
    if (!guard->foreign_keys) n++;
    return n;
}
