/* db partial-index guard module (db-30): see
   partial_index_guard_db30.h. */
#include "partial_index_guard_db30.h"
#include <stddef.h>
#include <string.h>

/* All table/index names below are fixed
   literals from db.c's schema; no identifier
   is ever taken from caller input or from the
   database under audit, so the PRAGMA strings
   need no quoting or binding (PRAGMA does not
   accept bound parameters for identifiers
   anyway). Names read back are only compared. */

/* SQLite identifiers are case-insensitive, so
   an index created as IDX_TASKS_ROOM is the
   canonical index and is judged on its own
   partial flag, not read as missing. */
static int text_is_ci(const unsigned char *text,
                      const char *want) {
    if (!text) return 0;
    const char *got = (const char *)text;
    for (;; got++, want++) {
        char a = *got, b = *want;
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = (char)(b - 'A' + 'a');
        if (a != b) return 0;
        if (a == '\0') return 1;
    }
}

static int check_one(sqlite3 *db, const char *table,
                     const char *index_name,
                     int *verdict) {
    /* PRAGMA index_list columns: seq, name,
       unique, origin, partial. The partial
       flag (column 4) is the whole audit: the
       index guard already owns name, unique
       and columns, so they are not re-judged
       here. */
    char sql[64];
    size_t n = strlen(table);
    if (n + 24 >= sizeof sql)
        return TC_DB_PARTIAL_INDEX_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA index_list(", 18);
    memcpy(sql + 18, table, n);
    memcpy(sql + 18 + n, ")", 2);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL)
            != SQLITE_OK)
        return TC_DB_PARTIAL_INDEX_GUARD_ESQLITE;
    *verdict = TC_DB_PARTIAL_INDEX_MISSING;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (!text_is_ci(sqlite3_column_text(st, 1),
                        index_name))
            continue;
        /* A partial flag that cannot be read
           (a SQLite too old to report the
           column) cannot prove the index
           predicate-free: WRONG, never a clean
           verdict on no evidence. */
        *verdict = (sqlite3_column_count(st) > 4
                    && sqlite3_column_int(st, 4) == 0)
            ? TC_DB_PARTIAL_INDEX_CLEAN
            : TC_DB_PARTIAL_INDEX_WRONG;
        break;
    }
    sqlite3_finalize(st);
    if (*verdict == TC_DB_PARTIAL_INDEX_MISSING
            && rc != SQLITE_DONE)
        return TC_DB_PARTIAL_INDEX_GUARD_ESQLITE;
    return TC_DB_PARTIAL_INDEX_GUARD_OK;
}

int tc_db_partial_index_guard_check(
        sqlite3 *db, tc_db_partial_index_guard *out) {
    if (!db || !out)
        return TC_DB_PARTIAL_INDEX_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *index_name;
        size_t field_offset;
    } checks[] = {
        { "messages", "idx_messages_room",
          offsetof(tc_db_partial_index_guard,
                   messages_room) },
        { "tasks", "idx_tasks_room",
          offsetof(tc_db_partial_index_guard,
                   tasks_room) },
        { "members", "idx_members_agent",
          offsetof(tc_db_partial_index_guard,
                   members_agent) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0]; i++) {
        int *field =
            (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].index_name, field)
                != TC_DB_PARTIAL_INDEX_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_PARTIAL_INDEX_GUARD_ESQLITE;
        }
    }
    return TC_DB_PARTIAL_INDEX_GUARD_OK;
}

long tc_db_partial_index_guard_problems(
        const tc_db_partial_index_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->messages_room
            != TC_DB_PARTIAL_INDEX_CLEAN) n++;
    if (guard->tasks_room
            != TC_DB_PARTIAL_INDEX_CLEAN) n++;
    if (guard->members_agent
            != TC_DB_PARTIAL_INDEX_CLEAN) n++;
    return n;
}
