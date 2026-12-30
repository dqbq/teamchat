/* db INCLUDE-index guard module (db-33): see
   include_index_guard_db33.h. */
#include "include_index_guard_db33.h"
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
   payload, not read as missing. */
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

static int pragma_stmt(sqlite3 *db, const char *pragma,
                       const char *name,
                       sqlite3_stmt **st) {
    char sql[64];
    size_t p = strlen(pragma), n = strlen(name);
    if (p + n + 10 >= sizeof sql)
        return TC_DB_INCLUDE_INDEX_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA ", 7);
    memcpy(sql + 7, pragma, p);
    sql[7 + p] = '(';
    memcpy(sql + 8 + p, name, n);
    memcpy(sql + 8 + p + n, ")", 2);
    if (sqlite3_prepare_v2(db, sql, -1, st, NULL)
            != SQLITE_OK)
        return TC_DB_INCLUDE_INDEX_GUARD_ESQLITE;
    return TC_DB_INCLUDE_INDEX_GUARD_OK;
}

static int check_one(sqlite3 *db, const char *table,
                     const char *index_name,
                     int *verdict) {
    /* Existence first, on the index's own
       table: PRAGMA index_xinfo alone would
       happily judge a same-name index squatting
       on another table. */
    sqlite3_stmt *st = NULL;
    if (pragma_stmt(db, "index_list", table, &st)
            != TC_DB_INCLUDE_INDEX_GUARD_OK)
        return TC_DB_INCLUDE_INDEX_GUARD_ESQLITE;
    *verdict = TC_DB_INCLUDE_INDEX_MISSING;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (text_is_ci(sqlite3_column_text(st, 1),
                       index_name)) {
            *verdict = TC_DB_INCLUDE_INDEX_CLEAN;
            break;
        }
    }
    sqlite3_finalize(st);
    if (*verdict == TC_DB_INCLUDE_INDEX_MISSING) {
        if (rc != SQLITE_DONE)
            return TC_DB_INCLUDE_INDEX_GUARD_ESQLITE;
        return TC_DB_INCLUDE_INDEX_GUARD_OK;
    }
    /* PRAGMA index_xinfo columns: seqno, cid,
       name, desc, coll, key. A non-key row
       (column 5 = 0) with a real column id
       (column 1 >= 0) is an INCLUDE payload
       column, and that pair is the whole audit:
       the index guard already owns name, unique
       and key columns, the partial guard the
       predicate and the DESC guard key direction,
       so none of those are re-judged here. The
       rowid tail (cid=-1) every index carries is
       not a payload, and expression keys
       (cid=-2, key=1) are the index guard's
       fault, not this one's. */
    if (pragma_stmt(db, "index_xinfo", index_name, &st)
            != TC_DB_INCLUDE_INDEX_GUARD_OK)
        return TC_DB_INCLUDE_INDEX_GUARD_ESQLITE;
    long keys = 0;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (sqlite3_column_count(st) <= 5)
            continue;
        if (sqlite3_column_int(st, 5) != 0) {
            keys++;
            continue;
        }
        if (sqlite3_column_int(st, 1) >= 0)
            *verdict = TC_DB_INCLUDE_INDEX_WRONG;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE)
        return TC_DB_INCLUDE_INDEX_GUARD_ESQLITE;
    /* An existing index reporting no readable
       key rows cannot be proven key-only:
       WRONG, never a clean verdict on no
       evidence. */
    if (keys == 0)
        *verdict = TC_DB_INCLUDE_INDEX_WRONG;
    return TC_DB_INCLUDE_INDEX_GUARD_OK;
}

int tc_db_include_index_guard_check(
        sqlite3 *db, tc_db_include_index_guard *out) {
    if (!db || !out)
        return TC_DB_INCLUDE_INDEX_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *index_name;
        size_t field_offset;
    } checks[] = {
        { "messages", "idx_messages_room",
          offsetof(tc_db_include_index_guard,
                   messages_room) },
        { "tasks", "idx_tasks_room",
          offsetof(tc_db_include_index_guard,
                   tasks_room) },
        { "members", "idx_members_agent",
          offsetof(tc_db_include_index_guard,
                   members_agent) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0]; i++) {
        int *field =
            (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].index_name, field)
                != TC_DB_INCLUDE_INDEX_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_INCLUDE_INDEX_GUARD_ESQLITE;
        }
    }
    return TC_DB_INCLUDE_INDEX_GUARD_OK;
}

long tc_db_include_index_guard_problems(
        const tc_db_include_index_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->messages_room
            != TC_DB_INCLUDE_INDEX_CLEAN) n++;
    if (guard->tasks_room
            != TC_DB_INCLUDE_INDEX_CLEAN) n++;
    if (guard->members_agent
            != TC_DB_INCLUDE_INDEX_CLEAN) n++;
    return n;
}
