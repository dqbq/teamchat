/* db null-default guard module
   (db-59): see
   null_default_guard_db59.h. */
#include "null_default_guard_db59.h"
#include <string.h>

/* The table name and count
   query below are fixed
   literals from db.c's schema;
   no identifier is ever taken
   from caller input or from
   the database under audit, and
   nothing read back is
   executed. Only the stored
   NULL is judged: a present
   status of any shape or
   storage class belongs to the
   db-54 and db-48 verdicts,
   never to this one, and
   messages.reply_to is not
   read at all (NULL there is
   the legacy opener spelling
   db-13 pins healthy). */

/* 1 when an object named tasks
   exists with *is_table set, 0
   when absent, ESQLITE on
   query failure. A view can
   report a status column just
   like a table, so existence
   alone cannot tell them
   apart. */
static int find_object(sqlite3 *db,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM"
            " sqlite_master WHERE name='tasks'",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_NULL_DEFAULT_GUARD_ESQLITE;
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found) {
        const unsigned char *type =
            sqlite3_column_text(st, 0);
        *is_table = type
            && strcmp((const char *)type,
                      "table") == 0;
    }
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_NULL_DEFAULT_GUARD_ESQLITE;
    return found;
}

/* 1 when zero tasks store
   status NULL, 0 when any do
   or tasks carries no readable
   status column (a table that
   cannot be proven defaulted
   reads WRONG, never clean on
   no evidence), ESQLITE when
   the count itself cannot run
   to a row. */
static int null_status_ok(sqlite3 *db) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT COUNT(*) FROM tasks"
            " WHERE status IS NULL",
            -1, &st, NULL) != SQLITE_OK)
        return 0;
    int rc = sqlite3_step(st);
    long long nulls = -1;
    if (rc == SQLITE_ROW)
        nulls = sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW)
        return TC_DB_NULL_DEFAULT_GUARD_ESQLITE;
    return nulls == 0;
}

int tc_db_null_default_guard_check(
        sqlite3 *db,
        tc_db_null_default_guard *out) {
    if (!db || !out)
        return TC_DB_NULL_DEFAULT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    int is_table = 0;
    int found = find_object(db, &is_table);
    if (found
            == TC_DB_NULL_DEFAULT_GUARD_ESQLITE) {
        memset(out, 0, sizeof *out);
        return found;
    }
    if (!found) {
        out->tasks_status
            = TC_DB_NULL_DEFAULT_MISSING;
        return TC_DB_NULL_DEFAULT_GUARD_OK;
    }
    if (!is_table) {
        out->tasks_status
            = TC_DB_NULL_DEFAULT_WRONG;
        return TC_DB_NULL_DEFAULT_GUARD_OK;
    }
    int clean = null_status_ok(db);
    if (clean
            == TC_DB_NULL_DEFAULT_GUARD_ESQLITE) {
        memset(out, 0, sizeof *out);
        return clean;
    }
    out->tasks_status = clean
        ? TC_DB_NULL_DEFAULT_CLEAN
        : TC_DB_NULL_DEFAULT_WRONG;
    return TC_DB_NULL_DEFAULT_GUARD_OK;
}

long tc_db_null_default_guard_problems(
        const tc_db_null_default_guard *guard) {
    if (!guard) return -1;
    return guard->tasks_status
            != TC_DB_NULL_DEFAULT_CLEAN;
}
