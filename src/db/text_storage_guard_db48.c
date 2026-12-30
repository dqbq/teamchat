/* db text-storage guard module
   (db-48): see
   text_storage_guard_db48.h. */
#include "text_storage_guard_db48.h"
#include <stddef.h>
#include <string.h>

/* All table names and count queries
   below are fixed literals from
   db.c's schema; no identifier is
   ever taken from caller input or
   from the database under audit,
   and nothing read back is
   executed. */

/* 1 when an object named table
   exists with *is_table set, 0 when
   absent, ESQLITE on query failure.
   A view can report TEXT columns
   just like a table, so existence
   alone cannot tell them apart. */
static int find_object(sqlite3 *db,
                       const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM"
            " sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_TEXT_STORAGE_GUARD_ESQLITE;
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
        return TC_DB_TEXT_STORAGE_GUARD_ESQLITE;
    return found;
}

/* 1 when the fixed count query
   finds no present value stored as
   a non-text class in a TEXT
   column, 0 when it finds one or
   the table carries no readable
   TEXT column (a declaration that
   cannot be proven text-clean reads
   WRONG, never clean on no
   evidence), ESQLITE when the count
   itself cannot run. NULL values
   are excluded by the query: an
   absence is not a storage class. */
static int text_stored(sqlite3 *db,
                       const char *count_sql) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, count_sql,
                           -1, &st, NULL)
            != SQLITE_OK)
        return 0;
    int rc = sqlite3_step(st);
    long long bad = rc == SQLITE_ROW
        ? sqlite3_column_int64(st, 0) : -1;
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW)
        return TC_DB_TEXT_STORAGE_GUARD_ESQLITE;
    return bad == 0;
}

static int check_one(sqlite3 *db,
                     const char *table,
                     const char *count_sql,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table,
                            &is_table);
    if (found
            == TC_DB_TEXT_STORAGE_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_TEXT_STORAGE_MISSING;
        return TC_DB_TEXT_STORAGE_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_TEXT_STORAGE_WRONG;
        return TC_DB_TEXT_STORAGE_GUARD_OK;
    }
    int clean = text_stored(db, count_sql);
    if (clean
            == TC_DB_TEXT_STORAGE_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_TEXT_STORAGE_CLEAN
        : TC_DB_TEXT_STORAGE_WRONG;
    return TC_DB_TEXT_STORAGE_GUARD_OK;
}

int tc_db_text_storage_guard_check(
        sqlite3 *db,
        tc_db_text_storage_guard *out) {
    if (!db || !out)
        return TC_DB_TEXT_STORAGE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *count_sql;
        size_t field_offset;
    } checks[] = {
        { "agents",
          "SELECT COUNT(*) FROM agents WHERE"
          " typeof(name) NOT IN ('text','null')"
          " OR typeof(role)"
          " NOT IN ('text','null')"
          " OR typeof(created)"
          " NOT IN ('text','null')",
          offsetof(tc_db_text_storage_guard,
                   agents) },
        { "rooms",
          "SELECT COUNT(*) FROM rooms WHERE"
          " typeof(name) NOT IN ('text','null')"
          " OR typeof(topic)"
          " NOT IN ('text','null')"
          " OR typeof(created)"
          " NOT IN ('text','null')",
          offsetof(tc_db_text_storage_guard,
                   rooms) },
        { "tasks",
          "SELECT COUNT(*) FROM tasks WHERE"
          " typeof(task) NOT IN ('text','null')"
          " OR typeof(status)"
          " NOT IN ('text','null')"
          " OR typeof(created)"
          " NOT IN ('text','null')",
          offsetof(tc_db_text_storage_guard,
                   tasks) },
        { "messages",
          "SELECT COUNT(*) FROM messages WHERE"
          " typeof(body) NOT IN ('text','null')"
          " OR typeof(created)"
          " NOT IN ('text','null')",
          offsetof(tc_db_text_storage_guard,
                   messages) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0];
         i++) {
        int *field = (int *)((char *)out
            + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].count_sql,
                      field)
                != TC_DB_TEXT_STORAGE_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_TEXT_STORAGE_GUARD_ESQLITE;
        }
    }
    return TC_DB_TEXT_STORAGE_GUARD_OK;
}

long tc_db_text_storage_guard_problems(
        const tc_db_text_storage_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_TEXT_STORAGE_CLEAN) n++;
    if (guard->rooms
            != TC_DB_TEXT_STORAGE_CLEAN) n++;
    if (guard->tasks
            != TC_DB_TEXT_STORAGE_CLEAN) n++;
    if (guard->messages
            != TC_DB_TEXT_STORAGE_CLEAN) n++;
    return n;
}
