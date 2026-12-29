/* db index guard module (db-01): see index_guard.h. */
#include "index_guard.h"
#include <stddef.h>
#include <string.h>

/* All table/index/column names below are fixed literals from
   db.c's schema; no identifier is ever taken from caller input,
   so the PRAGMA strings need no quoting or binding (PRAGMA does
   not accept bound parameters for identifiers anyway). */

/* 1 when index_name exists on table, with *unique_out set;
   0 when absent; TC_DB_INDEX_GUARD_ESQLITE on query failure.
   PRAGMA index_list columns: seq, name, unique, origin, partial
   (the last two added in later SQLite versions; name/unique have
   been columns 1/2 since the pragma existed). */
static int find_index(sqlite3 *db, const char *table,
                      const char *index_name, int *unique_out) {
    char sql[96];
    /* table is a short fixed literal, checked by construction. */
    size_t n = strlen(table);
    if (n + 24 >= sizeof sql) return TC_DB_INDEX_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA index_list(", 18);
    memcpy(sql + 18, table, n);
    memcpy(sql + 18 + n, ")", 2);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_INDEX_GUARD_ESQLITE;
    int found = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        const unsigned char *name = sqlite3_column_text(st, 1);
        if (name && strcmp((const char *)name, index_name) == 0) {
            *unique_out = sqlite3_column_int(st, 2);
            found = 1;
            break;
        }
    }
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE) return TC_DB_INDEX_GUARD_ESQLITE;
    return found;
}

/* 1 when the index's columns are exactly cols[0..ncols) in order.
   PRAGMA index_info columns: seqno, cid, name. An expression
   column reports a NULL name and therefore never matches. */
static int columns_match(sqlite3 *db, const char *index_name,
                         const char *const *cols, size_t ncols) {
    char sql[96];
    size_t n = strlen(index_name);
    if (n + 24 >= sizeof sql) return TC_DB_INDEX_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA index_info(", 18);
    memcpy(sql + 18, index_name, n);
    memcpy(sql + 18 + n, ")", 2);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_INDEX_GUARD_ESQLITE;
    size_t seen = 0;
    int match = 1;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        const unsigned char *name = sqlite3_column_text(st, 2);
        if (seen >= ncols || !name
                || strcmp((const char *)name, cols[seen]) != 0)
            match = 0;
        seen++;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_INDEX_GUARD_ESQLITE;
    return match && seen == ncols;
}

static int check_one(sqlite3 *db, const char *table,
                     const char *index_name,
                     const char *const *cols, size_t ncols,
                     int *verdict) {
    int unique = 0;
    int found = find_index(db, table, index_name, &unique);
    if (found == TC_DB_INDEX_GUARD_ESQLITE) return found;
    if (!found) {
        *verdict = TC_DB_INDEX_MISSING;
        return TC_DB_INDEX_GUARD_OK;
    }
    if (unique) {
        *verdict = TC_DB_INDEX_WRONG;
        return TC_DB_INDEX_GUARD_OK;
    }
    int match = columns_match(db, index_name, cols, ncols);
    if (match == TC_DB_INDEX_GUARD_ESQLITE) return match;
    *verdict = match ? TC_DB_INDEX_PRESENT : TC_DB_INDEX_WRONG;
    return TC_DB_INDEX_GUARD_OK;
}

int tc_db_index_guard_check(sqlite3 *db, tc_db_index_guard *out) {
    if (!db || !out) return TC_DB_INDEX_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const char *const room_id_cols[] = { "room_id", "id" };
    static const char *const agent_cols[] = { "agent_id" };
    static const struct {
        const char *table;
        const char *index_name;
        const char *const *cols;
        size_t ncols;
        size_t field_offset;
    } checks[] = {
        { "messages", "idx_messages_room", room_id_cols, 2,
          offsetof(tc_db_index_guard, messages_room) },
        { "tasks", "idx_tasks_room", room_id_cols, 2,
          offsetof(tc_db_index_guard, tasks_room) },
        { "members", "idx_members_agent", agent_cols, 1,
          offsetof(tc_db_index_guard, members_agent) },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        int *field = (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, checks[i].index_name,
                      checks[i].cols, checks[i].ncols, field)
                != TC_DB_INDEX_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_INDEX_GUARD_ESQLITE;
        }
    }
    return TC_DB_INDEX_GUARD_OK;
}

long tc_db_index_guard_problems(const tc_db_index_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->messages_room != TC_DB_INDEX_PRESENT) n++;
    if (guard->tasks_room != TC_DB_INDEX_PRESENT) n++;
    if (guard->members_agent != TC_DB_INDEX_PRESENT) n++;
    return n;
}
