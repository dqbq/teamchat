/* db table guard module (db-01): see table_guard.h. */
#include "table_guard.h"
#include <stddef.h>
#include <string.h>

/* All table/column names below are fixed literals from db.c's
   schema; no identifier is ever taken from caller input, so the
   PRAGMA strings need no quoting or binding (PRAGMA does not
   accept bound parameters for identifiers anyway). */

typedef struct {
    const char *name;
    const char *type;
    int pk; /* primary-key slot, 0 = not in the key */
} tc_column_spec;

/* ASCII case-insensitive equality for declared types: SQLite
   preserves the case the schema was written with, and "text"
   is the same column type as "TEXT". */
static int type_equal(const char *a, const char *b) {
    while (*a && *b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/* 1 when an object named table exists with *is_table set,
   0 when absent, TC_DB_TABLE_GUARD_ESQLITE on query failure.
   A view reports its columns through table_info just like a
   table, so existence alone cannot tell them apart. */
static int find_object(sqlite3 *db, const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_TABLE_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found) {
        const unsigned char *type = sqlite3_column_text(st, 0);
        *is_table = type && strcmp((const char *)type, "table") == 0;
    }
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_TABLE_GUARD_ESQLITE;
    return found;
}

/* 1 when table's columns are exactly cols[0..ncols) in order,
   name, declared type and primary-key slot all matching.
   PRAGMA table_info columns: cid, name, type, notnull, dflt, pk.
   A generated/hidden column does not appear here; an extra
   ordinary column makes the count differ and reads WRONG. */
static int columns_match(sqlite3 *db, const char *table,
                         const tc_column_spec *cols, size_t ncols) {
    char sql[96];
    size_t n = strlen(table);
    if (n + 24 >= sizeof sql) return TC_DB_TABLE_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA table_info(", 18);
    memcpy(sql + 18, table, n);
    memcpy(sql + 18 + n, ")", 2);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_TABLE_GUARD_ESQLITE;
    size_t seen = 0;
    int match = 1;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        const unsigned char *name = sqlite3_column_text(st, 1);
        const unsigned char *type = sqlite3_column_text(st, 2);
        int pk = sqlite3_column_int(st, 5);
        if (seen >= ncols || !name || !type
                || strcmp((const char *)name, cols[seen].name) != 0
                || !type_equal((const char *)type, cols[seen].type)
                || pk != cols[seen].pk)
            match = 0;
        seen++;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_TABLE_GUARD_ESQLITE;
    return match && seen == ncols;
}

static int check_one(sqlite3 *db, const char *table,
                     const tc_column_spec *cols, size_t ncols,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table, &is_table);
    if (found == TC_DB_TABLE_GUARD_ESQLITE) return found;
    if (!found) {
        *verdict = TC_DB_TABLE_MISSING;
        return TC_DB_TABLE_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_TABLE_WRONG;
        return TC_DB_TABLE_GUARD_OK;
    }
    int match = columns_match(db, table, cols, ncols);
    if (match == TC_DB_TABLE_GUARD_ESQLITE) return match;
    *verdict = match ? TC_DB_TABLE_PRESENT : TC_DB_TABLE_WRONG;
    return TC_DB_TABLE_GUARD_OK;
}

int tc_db_table_guard_check(sqlite3 *db, tc_db_table_guard *out) {
    if (!db || !out) return TC_DB_TABLE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const tc_column_spec agents_cols[] = {
        { "id", "INTEGER", 1 }, { "name", "TEXT", 0 },
        { "role", "TEXT", 0 }, { "created", "TEXT", 0 },
    };
    static const tc_column_spec rooms_cols[] = {
        { "id", "INTEGER", 1 }, { "name", "TEXT", 0 },
        { "topic", "TEXT", 0 }, { "created", "TEXT", 0 },
    };
    static const tc_column_spec members_cols[] = {
        { "room_id", "INTEGER", 1 }, { "agent_id", "INTEGER", 2 },
    };
    static const tc_column_spec tasks_cols[] = {
        { "id", "INTEGER", 1 }, { "room_id", "INTEGER", 0 },
        { "agent_id", "INTEGER", 0 }, { "task", "TEXT", 0 },
        { "status", "TEXT", 0 }, { "created", "TEXT", 0 },
    };
    static const tc_column_spec messages_cols[] = {
        { "id", "INTEGER", 1 }, { "room_id", "INTEGER", 0 },
        { "agent_id", "INTEGER", 0 }, { "body", "TEXT", 0 },
        { "created", "TEXT", 0 }, { "reply_to", "INTEGER", 0 },
    };
    static const struct {
        const char *table;
        const tc_column_spec *cols;
        size_t ncols;
        size_t field_offset;
    } checks[] = {
        { "agents", agents_cols, 4,
          offsetof(tc_db_table_guard, agents) },
        { "rooms", rooms_cols, 4,
          offsetof(tc_db_table_guard, rooms) },
        { "members", members_cols, 2,
          offsetof(tc_db_table_guard, members) },
        { "tasks", tasks_cols, 6,
          offsetof(tc_db_table_guard, tasks) },
        { "messages", messages_cols, 6,
          offsetof(tc_db_table_guard, messages) },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        int *field = (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, checks[i].cols,
                      checks[i].ncols, field)
                != TC_DB_TABLE_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_TABLE_GUARD_ESQLITE;
        }
    }
    return TC_DB_TABLE_GUARD_OK;
}

long tc_db_table_guard_problems(const tc_db_table_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents != TC_DB_TABLE_PRESENT) n++;
    if (guard->rooms != TC_DB_TABLE_PRESENT) n++;
    if (guard->members != TC_DB_TABLE_PRESENT) n++;
    if (guard->tasks != TC_DB_TABLE_PRESENT) n++;
    if (guard->messages != TC_DB_TABLE_PRESENT) n++;
    return n;
}
