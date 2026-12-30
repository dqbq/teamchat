/* db extra-default guard module
   (db-46): see
   extra_default_guard_db46.h. */
#include "extra_default_guard_db46.h"
#include <stddef.h>
#include <string.h>

/* All table/column names below are
   fixed literals from db.c's schema;
   no identifier is ever taken from
   caller input, so the PRAGMA
   strings need no quoting or
   binding (PRAGMA does not accept
   bound parameters for identifiers
   anyway). */

/* 1 when an object named table
   exists with *is_table set, 0 when
   absent, ESQLITE on query failure.
   A view reports its columns
   through table_info just like a
   table (with dflt_value always
   NULL), so existence alone cannot
   tell them apart. */
static int find_object(sqlite3 *db,
                       const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM"
            " sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE;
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
        return TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE;
    return found;
}

/* 1 when every expected-default-free
   column cols[0..ncols) of table is
   present in table_info with
   dflt_value NULL. PRAGMA table_info
   columns: cid, name, type, notnull,
   dflt_value, pk. Columns outside
   the expected set (the declared-
   default six, any extra column)
   are other guards' verdicts and
   are not re-judged here. An
   explicit DEFAULT NULL reports the
   text "NULL", not SQL NULL, so it
   reads as the extra declaration it
   is. */
static int default_free_match(
        sqlite3 *db, const char *table,
        const char *const *cols,
        size_t ncols) {
    char sql[96];
    size_t n = strlen(table);
    if (n + 24 >= sizeof sql)
        return TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA table_info(", 18);
    memcpy(sql + 18, table, n);
    memcpy(sql + 18 + n, ")", 2);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1,
                           &st, NULL)
            != SQLITE_OK)
        return TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE;
    size_t found = 0;
    int match = 1;
    int rc;
    while ((rc = sqlite3_step(st))
               == SQLITE_ROW) {
        const unsigned char *name =
            sqlite3_column_text(st, 1);
        if (!name) continue;
        for (size_t i = 0; i < ncols; i++) {
            if (strcmp((const char *)name,
                       cols[i]) != 0)
                continue;
            found++;
            if (sqlite3_column_type(st, 4)
                    != SQLITE_NULL)
                match = 0;
        }
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE)
        return TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE;
    return match && found == ncols;
}

static int check_one(
        sqlite3 *db, const char *table,
        const char *const *cols,
        size_t ncols, int *verdict) {
    int is_table = 0;
    int found = find_object(db, table,
                            &is_table);
    if (found
            == TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_EXTRA_DEFAULT_MISSING;
        return TC_DB_EXTRA_DEFAULT_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_EXTRA_DEFAULT_WRONG;
        return TC_DB_EXTRA_DEFAULT_GUARD_OK;
    }
    int match = default_free_match(
        db, table, cols, ncols);
    if (match
            == TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE)
        return match;
    *verdict = match
        ? TC_DB_EXTRA_DEFAULT_CLEAN
        : TC_DB_EXTRA_DEFAULT_WRONG;
    return TC_DB_EXTRA_DEFAULT_GUARD_OK;
}

int tc_db_extra_default_guard_check(
        sqlite3 *db,
        tc_db_extra_default_guard *out) {
    if (!db || !out)
        return TC_DB_EXTRA_DEFAULT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const char *const agents_cols[] = {
        "id", "name", "role",
    };
    static const char *const rooms_cols[] = {
        "id", "name", "topic",
    };
    static const char *const members_cols[] = {
        "room_id", "agent_id",
    };
    static const char *const tasks_cols[] = {
        "id", "room_id", "agent_id", "task",
    };
    static const char *const messages_cols[] = {
        "id", "room_id", "agent_id", "body",
    };
    static const struct {
        const char *table;
        const char *const *cols;
        size_t ncols;
        size_t field_offset;
    } checks[] = {
        { "agents", agents_cols, 3,
          offsetof(tc_db_extra_default_guard,
                   agents) },
        { "rooms", rooms_cols, 3,
          offsetof(tc_db_extra_default_guard,
                   rooms) },
        { "members", members_cols, 2,
          offsetof(tc_db_extra_default_guard,
                   members) },
        { "tasks", tasks_cols, 4,
          offsetof(tc_db_extra_default_guard,
                   tasks) },
        { "messages", messages_cols, 4,
          offsetof(tc_db_extra_default_guard,
                   messages) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0];
         i++) {
        int *field = (int *)((char *)out
            + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].cols,
                      checks[i].ncols, field)
                != TC_DB_EXTRA_DEFAULT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE;
        }
    }
    return TC_DB_EXTRA_DEFAULT_GUARD_OK;
}

long tc_db_extra_default_guard_problems(
        const tc_db_extra_default_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_EXTRA_DEFAULT_CLEAN) n++;
    if (guard->rooms
            != TC_DB_EXTRA_DEFAULT_CLEAN) n++;
    if (guard->members
            != TC_DB_EXTRA_DEFAULT_CLEAN) n++;
    if (guard->tasks
            != TC_DB_EXTRA_DEFAULT_CLEAN) n++;
    if (guard->messages
            != TC_DB_EXTRA_DEFAULT_CLEAN) n++;
    return n;
}
