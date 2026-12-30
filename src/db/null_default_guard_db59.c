/* db null-default guard module
   (db-59): see
   null_default_guard_db59.h. */
#include "null_default_guard_db59.h"
#include <stddef.h>
#include <string.h>

/* All table names and count
   queries below are fixed
   literals from db.c's schema;
   no identifier is ever taken
   from caller input or from
   the database under audit, and
   nothing read back is
   executed. Only the stored
   NULL is judged: a present
   value of any shape or
   storage class belongs to the
   db-54, orphan and db-48
   verdicts, never to this one. */

/* 1 when an object named table
   exists with *is_table set, 0
   when absent, ESQLITE on
   query failure. A view can
   report a status column just
   like a table, so existence
   alone cannot tell them
   apart. */
static int find_object(sqlite3 *db,
                       const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM"
            " sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_NULL_DEFAULT_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1,
                      SQLITE_TRANSIENT);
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

/* 1 when the fixed count query
   reads zero rows storing the
   column NULL, 0 when it reads
   any or the table carries no
   readable column (a table that
   cannot be proven defaulted
   reads WRONG, never clean on
   no evidence), ESQLITE when
   the count itself cannot run
   to a row. */
static int null_default_ok(
        sqlite3 *db, const char *count_sql) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, count_sql,
                           -1, &st, NULL)
            != SQLITE_OK)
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

static int check_one(sqlite3 *db,
                     const char *table,
                     const char *count_sql,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table,
                            &is_table);
    if (found
            == TC_DB_NULL_DEFAULT_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_NULL_DEFAULT_MISSING;
        return TC_DB_NULL_DEFAULT_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_NULL_DEFAULT_WRONG;
        return TC_DB_NULL_DEFAULT_GUARD_OK;
    }
    int clean = null_default_ok(db,
                                count_sql);
    if (clean
            == TC_DB_NULL_DEFAULT_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_NULL_DEFAULT_CLEAN
        : TC_DB_NULL_DEFAULT_WRONG;
    return TC_DB_NULL_DEFAULT_GUARD_OK;
}

int tc_db_null_default_guard_check(
        sqlite3 *db,
        tc_db_null_default_guard *out) {
    if (!db || !out)
        return TC_DB_NULL_DEFAULT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *count_sql;
        size_t field_offset;
    } checks[] = {
        { "tasks",
          "SELECT COUNT(*) FROM tasks"
          " WHERE status IS NULL",
          offsetof(tc_db_null_default_guard,
                   tasks_status) },
        { "messages",
          "SELECT COUNT(*) FROM messages"
          " WHERE reply_to IS NULL",
          offsetof(tc_db_null_default_guard,
                   messages_reply_to) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0];
         i++) {
        int *field = (int *)((char *)out
            + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].count_sql,
                      field)
                != TC_DB_NULL_DEFAULT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_NULL_DEFAULT_GUARD_ESQLITE;
        }
    }
    return TC_DB_NULL_DEFAULT_GUARD_OK;
}

long tc_db_null_default_guard_problems(
        const tc_db_null_default_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->tasks_status
            != TC_DB_NULL_DEFAULT_CLEAN) n++;
    if (guard->messages_reply_to
            != TC_DB_NULL_DEFAULT_CLEAN) n++;
    return n;
}
