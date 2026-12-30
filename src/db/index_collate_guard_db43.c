/* db index-collate guard module
   (db-43): see
   index_collate_guard_db43.h. */
#include "index_collate_guard_db43.h"
#include <stddef.h>
#include <string.h>

/* All table/index names below are
   fixed literals from db.c's schema;
   no identifier is ever taken from
   caller input or from the database
   under audit, so the PRAGMA
   strings need no quoting or
   binding (PRAGMA does not accept
   bound parameters for identifiers
   anyway). Names read back are only
   compared. */

/* SQLite identifiers and collation
   names are case-insensitive, so an
   index created as IDX_TASKS_ROOM
   is the canonical index, and a key
   declared COLLATE binary is the
   BINARY comparison db.c intends. */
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

static int pragma_stmt(sqlite3 *db,
                       const char *pragma,
                       const char *name,
                       sqlite3_stmt **st) {
    char sql[64];
    size_t p = strlen(pragma), n = strlen(name);
    if (p + n + 10 >= sizeof sql)
        return TC_DB_INDEX_COLLATE_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA ", 7);
    memcpy(sql + 7, pragma, p);
    sql[7 + p] = '(';
    memcpy(sql + 8 + p, name, n);
    memcpy(sql + 8 + p + n, ")", 2);
    if (sqlite3_prepare_v2(db, sql, -1, st, NULL)
            != SQLITE_OK)
        return TC_DB_INDEX_COLLATE_GUARD_ESQLITE;
    return TC_DB_INDEX_COLLATE_GUARD_OK;
}

static int check_one(sqlite3 *db, const char *table,
                     const char *index_name,
                     int *verdict) {
    /* Existence first, on the index's
       own table: PRAGMA index_xinfo
       alone would happily judge a
       same-name index squatting on
       another table. */
    sqlite3_stmt *st = NULL;
    if (pragma_stmt(db, "index_list", table, &st)
            != TC_DB_INDEX_COLLATE_GUARD_OK)
        return TC_DB_INDEX_COLLATE_GUARD_ESQLITE;
    *verdict = TC_DB_INDEX_COLLATE_MISSING;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (text_is_ci(sqlite3_column_text(st, 1),
                       index_name)) {
            *verdict = TC_DB_INDEX_COLLATE_CLEAN;
            break;
        }
    }
    sqlite3_finalize(st);
    if (*verdict == TC_DB_INDEX_COLLATE_MISSING) {
        if (rc != SQLITE_DONE)
            return TC_DB_INDEX_COLLATE_GUARD_ESQLITE;
        return TC_DB_INDEX_COLLATE_GUARD_OK;
    }
    /* PRAGMA index_xinfo columns:
       seqno, cid, name, desc, coll,
       key. The coll column (column 4)
       on key rows (column 5) is the
       whole audit: the index guard
       already owns name, unique and
       columns, the partial guard the
       predicate and the DESC guard the
       direction, so none of those are
       re-judged here. Non-key rows
       (rowid, included columns) carry
       no key comparison. */
    if (pragma_stmt(db, "index_xinfo", index_name,
                    &st)
            != TC_DB_INDEX_COLLATE_GUARD_OK)
        return TC_DB_INDEX_COLLATE_GUARD_ESQLITE;
    long keys = 0;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (sqlite3_column_count(st) <= 5
                || sqlite3_column_int(st, 5) == 0)
            continue;
        keys++;
        if (!text_is_ci(sqlite3_column_text(st, 4),
                        "BINARY"))
            *verdict = TC_DB_INDEX_COLLATE_WRONG;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE)
        return TC_DB_INDEX_COLLATE_GUARD_ESQLITE;
    /* An existing index reporting no
       readable key rows cannot be
       proven BINARY: WRONG, never a
       clean verdict on no evidence. */
    if (keys == 0)
        *verdict = TC_DB_INDEX_COLLATE_WRONG;
    return TC_DB_INDEX_COLLATE_GUARD_OK;
}

int tc_db_index_collate_guard_check(
        sqlite3 *db,
        tc_db_index_collate_guard *out) {
    if (!db || !out)
        return TC_DB_INDEX_COLLATE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *index_name;
        size_t field_offset;
    } checks[] = {
        { "messages", "idx_messages_room",
          offsetof(tc_db_index_collate_guard,
                   messages_room) },
        { "tasks", "idx_tasks_room",
          offsetof(tc_db_index_collate_guard,
                   tasks_room) },
        { "members", "idx_members_agent",
          offsetof(tc_db_index_collate_guard,
                   members_agent) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0]; i++) {
        int *field =
            (int *)((char *)out
                    + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].index_name, field)
                != TC_DB_INDEX_COLLATE_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_INDEX_COLLATE_GUARD_ESQLITE;
        }
    }
    return TC_DB_INDEX_COLLATE_GUARD_OK;
}

long tc_db_index_collate_guard_problems(
        const tc_db_index_collate_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->messages_room
            != TC_DB_INDEX_COLLATE_CLEAN) n++;
    if (guard->tasks_room
            != TC_DB_INDEX_COLLATE_CLEAN) n++;
    if (guard->members_agent
            != TC_DB_INDEX_COLLATE_CLEAN) n++;
    return n;
}
