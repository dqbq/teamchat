/* db not-null guard module (db-05): see notnull_guard.h. */
#include "notnull_guard.h"
#include <stddef.h>
#include <string.h>

/* All table/column names below are fixed literals from db.c's
   schema, so the PRAGMA identifier needs no escaping: nothing
   here is taken from the database under audit. */

static int text_is(const unsigned char *text, const char *want) {
    return text && strcmp((const char *)text, want) == 0;
}

/* 1 when an object named table exists with *is_table set,
   0 when absent, ESQLITE on query failure. A view reports its
   columns through table_info just like a table, so existence
   alone cannot tell them apart -- and a view enforces no
   NOT NULL on writes at all. */
static int find_object(sqlite3 *db, const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_NOTNULL_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found)
        *is_table = text_is(sqlite3_column_text(st, 0), "table");
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_NOTNULL_GUARD_ESQLITE;
    return found;
}

/* 1 when table's column is declared NOT NULL, 0 when the
   column is absent or nullable, ESQLITE on query failure.
   PRAGMA table_info columns: cid, name, type, notnull,
   dflt_value, pk. */
static int notnull_matches(sqlite3 *db, const char *table,
                           const char *column) {
    char sql[128];
    size_t n = strlen(table);
    if (n + 24 >= sizeof sql) return TC_DB_NOTNULL_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA table_info(\"", 19);
    memcpy(sql + 19, table, n);
    memcpy(sql + 19 + n, "\")", 3);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_NOTNULL_GUARD_ESQLITE;
    int verdict = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (text_is(sqlite3_column_text(st, 1), column))
            verdict = sqlite3_column_int(st, 3) != 0;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_NOTNULL_GUARD_ESQLITE;
    return verdict;
}

static int check_one(sqlite3 *db, const char *table,
                     const char *column, int *verdict) {
    int is_table = 0;
    int found = find_object(db, table, &is_table);
    if (found == TC_DB_NOTNULL_GUARD_ESQLITE) return found;
    if (!found) {
        *verdict = TC_DB_NOTNULL_MISSING;
        return TC_DB_NOTNULL_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_NOTNULL_WRONG;
        return TC_DB_NOTNULL_GUARD_OK;
    }
    int match = notnull_matches(db, table, column);
    if (match == TC_DB_NOTNULL_GUARD_ESQLITE) return match;
    *verdict = match ? TC_DB_NOTNULL_PRESENT : TC_DB_NOTNULL_WRONG;
    return TC_DB_NOTNULL_GUARD_OK;
}

int tc_db_notnull_guard_check(sqlite3 *db,
                              tc_db_notnull_guard *out) {
    if (!db || !out) return TC_DB_NOTNULL_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *column;
        size_t field_offset;
    } checks[] = {
        { "agents", "role",
          offsetof(tc_db_notnull_guard, agents_role) },
        { "rooms", "topic",
          offsetof(tc_db_notnull_guard, rooms_topic) },
        { "tasks", "task",
          offsetof(tc_db_notnull_guard, tasks_task) },
        { "messages", "body",
          offsetof(tc_db_notnull_guard, messages_body) },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        int *field = (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, checks[i].column, field)
                != TC_DB_NOTNULL_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_NOTNULL_GUARD_ESQLITE;
        }
    }
    return TC_DB_NOTNULL_GUARD_OK;
}

long tc_db_notnull_guard_problems(const tc_db_notnull_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents_role != TC_DB_NOTNULL_PRESENT) n++;
    if (guard->rooms_topic != TC_DB_NOTNULL_PRESENT) n++;
    if (guard->tasks_task != TC_DB_NOTNULL_PRESENT) n++;
    if (guard->messages_body != TC_DB_NOTNULL_PRESENT) n++;
    return n;
}
