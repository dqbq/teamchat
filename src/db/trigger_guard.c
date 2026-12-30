/* db trigger guard module (db-18): see trigger_guard.h. */
#include "trigger_guard.h"
#include <stddef.h>
#include <string.h>

/* All table names below are fixed literals from db.c's
   schema and are bound as parameters, never interpolated:
   nothing here is taken from the database under audit. */

static int text_is(const unsigned char *text, const char *want) {
    return text && strcmp((const char *)text, want) == 0;
}

/* 1 when an object named table exists with *is_table set,
   0 when absent, ESQLITE on query failure. A view can
   carry INSTEAD OF triggers that intercept writes, so it
   must not pass as the trigger-free table db.c intends. */
static int find_object(sqlite3 *db, const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_TRIGGER_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found)
        *is_table = text_is(sqlite3_column_text(st, 0), "table");
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_TRIGGER_GUARD_ESQLITE;
    return found;
}

/* Count of persistent triggers declared on table, or
   ESQLITE on query failure. tbl_name matches COLLATE
   NOCASE: SQLite identifiers are case-insensitive, so a
   trigger created ON AGENTS must not slip past a guard
   looking for agents. */
static long trigger_count(sqlite3 *db, const char *table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT COUNT(*) FROM sqlite_master"
            " WHERE type='trigger'"
            " AND tbl_name=?1 COLLATE NOCASE",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_TRIGGER_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    long count = (rc == SQLITE_ROW)
        ? (long)sqlite3_column_int64(st, 0)
        : TC_DB_TRIGGER_GUARD_ESQLITE;
    sqlite3_finalize(st);
    return count;
}

static int check_one(sqlite3 *db, const char *table,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table, &is_table);
    if (found == TC_DB_TRIGGER_GUARD_ESQLITE) return found;
    if (!found) {
        *verdict = TC_DB_TRIGGER_MISSING;
        return TC_DB_TRIGGER_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_TRIGGER_WRONG;
        return TC_DB_TRIGGER_GUARD_OK;
    }
    long count = trigger_count(db, table);
    if (count == TC_DB_TRIGGER_GUARD_ESQLITE)
        return TC_DB_TRIGGER_GUARD_ESQLITE;
    *verdict = count == 0 ? TC_DB_TRIGGER_CLEAN
                          : TC_DB_TRIGGER_WRONG;
    return TC_DB_TRIGGER_GUARD_OK;
}

int tc_db_trigger_guard_check(sqlite3 *db,
                              tc_db_trigger_guard *out) {
    if (!db || !out) return TC_DB_TRIGGER_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        size_t field_offset;
    } checks[] = {
        { "agents", offsetof(tc_db_trigger_guard, agents) },
        { "rooms", offsetof(tc_db_trigger_guard, rooms) },
        { "members", offsetof(tc_db_trigger_guard, members) },
        { "tasks", offsetof(tc_db_trigger_guard, tasks) },
        { "messages", offsetof(tc_db_trigger_guard, messages) },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        int *field = (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, field)
                != TC_DB_TRIGGER_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_TRIGGER_GUARD_ESQLITE;
        }
    }
    return TC_DB_TRIGGER_GUARD_OK;
}

long tc_db_trigger_guard_problems(const tc_db_trigger_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents != TC_DB_TRIGGER_CLEAN) n++;
    if (guard->rooms != TC_DB_TRIGGER_CLEAN) n++;
    if (guard->members != TC_DB_TRIGGER_CLEAN) n++;
    if (guard->tasks != TC_DB_TRIGGER_CLEAN) n++;
    if (guard->messages != TC_DB_TRIGGER_CLEAN) n++;
    return n;
}
