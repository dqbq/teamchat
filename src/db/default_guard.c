/* db default guard module (db-04): see default_guard.h. */
#include "default_guard.h"
#include <stddef.h>
#include <string.h>

/* All table/column names below are fixed literals from db.c's
   schema, so the PRAGMA identifier needs no escaping: nothing
   here is taken from the database under audit. */

static int text_is(const unsigned char *text, const char *want) {
    return text && strcmp((const char *)text, want) == 0;
}

/* 1 when an object named table exists with *is_table set,
   0 when absent, ESQLITE on query failure. A view has no
   column defaults, so existence alone cannot tell it apart
   from a table missing its DEFAULT. */
static int find_object(sqlite3 *db, const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_DEFAULT_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found)
        *is_table = text_is(sqlite3_column_text(st, 0), "table");
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_DEFAULT_GUARD_ESQLITE;
    return found;
}

/* 1 when table's column declares exactly the wanted default,
   0 when the column is absent or its default differs (a NULL
   dflt_value means no DEFAULT was declared at all), ESQLITE
   on query failure. PRAGMA table_info columns: cid, name,
   type, notnull, dflt_value, pk. */
static int default_matches(sqlite3 *db, const char *table,
                           const char *column, const char *want) {
    char sql[128];
    size_t n = strlen(table);
    if (n + 24 >= sizeof sql) return TC_DB_DEFAULT_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA table_info(\"", 19);
    memcpy(sql + 19, table, n);
    memcpy(sql + 19 + n, "\")", 3);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_DEFAULT_GUARD_ESQLITE;
    int verdict = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (text_is(sqlite3_column_text(st, 1), column))
            verdict = text_is(sqlite3_column_text(st, 4), want);
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_DEFAULT_GUARD_ESQLITE;
    return verdict;
}

static int check_one(sqlite3 *db, const char *table,
                     const char *column, const char *want,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table, &is_table);
    if (found == TC_DB_DEFAULT_GUARD_ESQLITE) return found;
    if (!found) {
        *verdict = TC_DB_DEFAULT_MISSING;
        return TC_DB_DEFAULT_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_DEFAULT_WRONG;
        return TC_DB_DEFAULT_GUARD_OK;
    }
    int match = default_matches(db, table, column, want);
    if (match == TC_DB_DEFAULT_GUARD_ESQLITE) return match;
    *verdict = match ? TC_DB_DEFAULT_PRESENT : TC_DB_DEFAULT_WRONG;
    return TC_DB_DEFAULT_GUARD_OK;
}

int tc_db_default_guard_check(sqlite3 *db, tc_db_default_guard *out) {
    if (!db || !out) return TC_DB_DEFAULT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *column;
        const char *want;
        size_t field_offset;
    } checks[] = {
        { "agents", "created", "CURRENT_TIMESTAMP",
          offsetof(tc_db_default_guard, agents_created) },
        { "rooms", "created", "CURRENT_TIMESTAMP",
          offsetof(tc_db_default_guard, rooms_created) },
        { "tasks", "status", "'assigned'",
          offsetof(tc_db_default_guard, tasks_status) },
        { "tasks", "created", "CURRENT_TIMESTAMP",
          offsetof(tc_db_default_guard, tasks_created) },
        { "messages", "created", "CURRENT_TIMESTAMP",
          offsetof(tc_db_default_guard, messages_created) },
        { "messages", "reply_to", "0",
          offsetof(tc_db_default_guard, messages_reply_to) },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        int *field = (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, checks[i].column,
                      checks[i].want, field)
                != TC_DB_DEFAULT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_DEFAULT_GUARD_ESQLITE;
        }
    }
    return TC_DB_DEFAULT_GUARD_OK;
}

long tc_db_default_guard_problems(const tc_db_default_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents_created != TC_DB_DEFAULT_PRESENT) n++;
    if (guard->rooms_created != TC_DB_DEFAULT_PRESENT) n++;
    if (guard->tasks_status != TC_DB_DEFAULT_PRESENT) n++;
    if (guard->tasks_created != TC_DB_DEFAULT_PRESENT) n++;
    if (guard->messages_created != TC_DB_DEFAULT_PRESENT) n++;
    if (guard->messages_reply_to != TC_DB_DEFAULT_PRESENT) n++;
    return n;
}
