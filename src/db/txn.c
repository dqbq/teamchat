#define _POSIX_C_SOURCE 199309L
#include "txn.h"
#include <string.h>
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

static int valid_savepoint_name(const char *name) {
    size_t len, i;
    if (!name) return 0;
    len = strlen(name);
    if (len == 0 || len > 64) return 0;
    if (!((name[0] >= 'A' && name[0] <= 'Z')
          || (name[0] >= 'a' && name[0] <= 'z') || name[0] == '_'))
        return 0;
    for (i = 1; i < len; i++) {
        char c = name[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
              || (c >= '0' && c <= '9') || c == '_'))
            return 0;
    }
    return 1;
}

static int savepoint_sql(sqlite3 *db, const char *verb, const char *name) {
    /* Longest verb (21) + space + longest name (64) + NUL fits. */
    char sql[96];
    size_t vlen, nlen;
    if (!db || !tc_txn_in_transaction(db)) return SQLITE_MISUSE;
    if (!valid_savepoint_name(name)) return SQLITE_MISUSE;
    vlen = strlen(verb);
    nlen = strlen(name);
    if (vlen + 1 + nlen + 1 > sizeof sql) return SQLITE_MISUSE;
    memcpy(sql, verb, vlen);
    sql[vlen] = ' ';
    memcpy(sql + vlen + 1, name, nlen + 1);
    return exec_sql(db, sql);
}

int tc_txn_savepoint(sqlite3 *db, const char *name) {
    return savepoint_sql(db, "SAVEPOINT", name);
}

int tc_txn_release(sqlite3 *db, const char *name) {
    return savepoint_sql(db, "RELEASE SAVEPOINT", name);
}

int tc_txn_rollback_to(sqlite3 *db, const char *name) {
    return savepoint_sql(db, "ROLLBACK TO SAVEPOINT", name);
}
