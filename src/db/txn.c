#define _POSIX_C_SOURCE 199309L
#include "txn.h"
#include <time.h>

static void sleep_ms(int ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static int exec_sql(sqlite3 *db, const char *sql) {
    char *err = NULL;
    int rc = sqlite3_exec(db, sql, NULL, NULL, &err);
    if (err) sqlite3_free(err);
    return rc;
}

int tc_txn_in_transaction(sqlite3 *db) {
    if (!db) return 0;
    return sqlite3_get_autocommit(db) == 0;
}

int tc_txn_begin(sqlite3 *db, tc_txn_mode mode, int max_attempts) {
    const char *sql;
    int delay = 1;
    if (!db) return SQLITE_MISUSE;
    if (tc_txn_in_transaction(db)) return SQLITE_MISUSE;
    switch (mode) {
    case TC_TXN_DEFERRED: sql = "BEGIN DEFERRED"; break;
    case TC_TXN_IMMEDIATE: sql = "BEGIN IMMEDIATE"; break;
    case TC_TXN_EXCLUSIVE: sql = "BEGIN EXCLUSIVE"; break;
    default: return SQLITE_MISUSE;
    }
    if (max_attempts < 1) max_attempts = 1;
    for (int attempt = 0; attempt < max_attempts; attempt++) {
        int rc = exec_sql(db, sql);
        if (rc == SQLITE_OK) return SQLITE_OK;
        if (rc != SQLITE_BUSY && rc != SQLITE_LOCKED) return rc;
        if (attempt + 1 < max_attempts) {
            sleep_ms(delay);
            if (delay < 50) delay *= 2;
        }
    }
    return SQLITE_BUSY;
}

int tc_txn_commit(sqlite3 *db) {
    if (!db || !tc_txn_in_transaction(db)) return SQLITE_MISUSE;
    return exec_sql(db, "COMMIT");
}

int tc_txn_rollback(sqlite3 *db) {
    if (!db || !tc_txn_in_transaction(db)) return SQLITE_MISUSE;
    return exec_sql(db, "ROLLBACK");
}
